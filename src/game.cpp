#include "game.h"
#include "utils.h"
#include "persistence.h"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cmath>

bool Game::init(int argc,char** argv){
    if(!renderer.init()) return false;
    if(!audio.init()) return false;
    persistence::ensureUserDirs();
    settings = persistence::loadSettings();
    profiles = persistence::loadProfiles();
    if(!profiles.empty()) activeProfile = profiles.front();
    playlists = activeProfile ? persistence::loadPlaylists(activeProfile->id) : std::vector<persistence::Playlist>{};
    for(int i=1;i<argc;i++){
        std::string a=argv[i];
        if(a=="--audio" && i+1<argc) loadAudio(argv[++i]);
        if(a=="--difficulty" && i+1<argc) difficulty=argv[++i];
        if(a=="--import-chart" && i+1<argc) importChart(argv[++i]);
    }
    state = GameState::Title;
    return true;
}

void Game::shutdown(){
    audio.shutdown();
    renderer.shutdown();
}

void Game::reset(bool reuse){
    projectiles.clear(); enemyShots.clear(); enemies.clear(); powerups.clear(); jumps.clear();
    player = Player();
    forwardSpeed = difficulty=="hard"?12: difficulty=="easy"?9:10;
    score=0; chartIndex=0; chartTime=0;
    if(reuse && !music.samples.empty()) audio.play(music,false);
    state = GameState::Playing;
}

void Game::loadAudio(const std::string& path){
    std::string ext = std::filesystem::path(path).extension().string();
    bool ok=false;
    if(ext==".ogg") ok=audio.loadOgg(path,music);
    else if(ext==".wav") ok=audio.loadWav(path,music);
    if(!ok){ SDL_Log("Failed to load audio %s", path.c_str()); return; }
    state = GameState::Analyzing;
    auto res = analyzer.analyze(music);
    uint32_t seed = fnv1a(res.frames.empty()? std::vector<float>{0}: music.samples);
    chart = chartGen.generate(res, seed, difficulty);
    chart.trackName = path;
    chartMode=true;
    state = GameState::Ready;
    toast={ "Ready: " + path, 2.f };
}

void Game::importChart(const std::string& path){
    std::ifstream f(path);
    if(!f) return;
    chart.events.clear();
    std::string line;
    while(std::getline(f,line)){
        std::istringstream ss(line);
        Event ev; int tp;
        ss>>ev.t>>tp>>ev.angle>>ev.span>>ev.enemyType>>ev.power;
        ev.type=(EventType)tp;
        chart.events.push_back(ev);
    }
    chartMode=true; state=GameState::Ready;
}

void Game::exportChart(const std::string& path){
    std::ofstream f(path);
    for(auto& ev: chart.events){
        f<<ev.t<<" "<<(int)ev.type<<" "<<ev.angle<<" "<<ev.span<<" "<<ev.enemyType<<" "<<ev.power<<"\n";
    }
}

void Game::applyPowerup(const std::string& k){
    if(k=="shield"){ player.shield=true; player.shieldHits=3; }
    else if(k=="spread"){ player.spread=6; }
    else if(k=="ring"){ player.ring=6; }
    else if(k=="weapon"){ player.weapon=6; }
    else if(k=="mult"){ player.mult=6; }
}

void Game::handleEvent(const SDL_Event& e){
    if(e.type==SDL_QUIT) state=GameState::GameOver;
    if(e.type==SDL_KEYDOWN){
        switch(e.key.keysym.sym){
            case SDLK_ESCAPE:
                if(state==GameState::Playing) state=GameState::Paused;
                else if(state==GameState::Paused) state=GameState::Playing;
                else state=GameState::Title;
                break;
            case SDLK_r: if(state==GameState::GameOver || state==GameState::PostRun) reset(true); break;
            case SDLK_v: firstPerson=!firstPerson; viewNotice=1.5f; break;
            case SDLK_m: audio.toggleMute(); break;
            case SDLK_PLUS: case SDLK_EQUALS: audio.setVolume(audio.getVolume()+0.05f); break;
            case SDLK_MINUS: audio.setVolume(audio.getVolume()-0.05f); break;
            case SDLK_SPACE: if(state==GameState::Playing) player.cooldown=0; break;
            case SDLK_w: case SDLK_UP: if(state==GameState::Playing && !player.jumping){ player.jumping=true; player.jumpT=0; } break;
            case SDLK_RETURN:
                if(state==GameState::Title || state==GameState::Ready || state==GameState::GameOver) reset(true);
                break;
        }
    }
}

void Game::spawnFromChart(float t){
    while(chartIndex<chart.events.size() && chart.events[chartIndex].t <= t){
        const Event& ev=chart.events[chartIndex];
        if(ev.type==EventType::Jump) jumps.push_back({ev.angle,40,ev.span,true});
        else if(ev.type==EventType::Enemy) enemies.push_back({ev.angle,40,0,ev.enemyType, ev.enemyType==1?2:1,0,true});
        else if(ev.type==EventType::Barrier) enemies.push_back({ev.angle,40,ev.span,2,3,0,true});
        else if(ev.type==EventType::Powerup) powerups.push_back({ev.angle,40, ev.power.empty()?"shield":ev.power,true});
        else if(ev.type==EventType::Drop) forwardSpeed += 0.5f;
        chartIndex++;
    }
}

void Game::update(float dt){
    if(toast.timer>0) toast.timer-=dt;
    if(state!=GameState::Playing) return;
    chartTime += dt;
    beatTimer += dt;
    spawnFromChart(chartTime);
    const Uint8* ks = SDL_GetKeyboardState(nullptr);
    float move=0;
    if(ks[SDL_SCANCODE_LEFT]||ks[SDL_SCANCODE_A]) move-=1;
    if(ks[SDL_SCANCODE_RIGHT]||ks[SDL_SCANCODE_D]) move+=1;
    player.angVel += move*6*dt;
    player.angVel -= player.angVel*4*dt;
    player.angle = wrapAngle(player.angle + player.angVel*dt);
    if(ks[SDL_SCANCODE_SPACE] && player.cooldown<=0){
        projectiles.push_back({player.angle,1,22,true});
        if(player.spread>0){
            projectiles.push_back({player.angle-0.2f,1,22,true});
            projectiles.push_back({player.angle+0.2f,1,22,true});
        }
        if(player.ring>0){
            for(int i=0;i<12;i++) projectiles.push_back({i/12.f*TWO_PI_F,1,18,true});
        }
        player.cooldown = player.weapon>0?0.08f:0.12f;
    }
    if(player.cooldown>0) player.cooldown-=dt;
    if(player.jumping){ player.jumpT+=dt; if(player.jumpT>=player.jumpDur){ player.jumping=false; } }
    for(auto& p: projectiles){ p.z += (p.speed+forwardSpeed)*dt; if(p.z>60) p.alive=false; }
    for(auto& p: enemyShots){ p.z += (-16+forwardSpeed*0.2f)*dt; if(p.z<0) p.alive=false; }
    for(auto& e: enemies){
        e.z -= forwardSpeed*dt;
        if(e.type==1){ e.timer-=dt; if(e.timer<=0){ e.timer=1.2f; enemyShots.push_back({e.angle,e.z,0,true}); } }
    }
    for(auto& j: jumps) j.z -= forwardSpeed*dt;
    for(auto& p: powerups) p.z -= forwardSpeed*dt;
    for(auto& j: jumps){
        if(j.z<=1.2f && !player.jumping && angDist(player.angle,j.angle)<j.span/2){ player.health-=20; j.alive=false; }
    }
    for(auto& s: enemyShots){
        if(s.z<=1 && angDist(player.angle,s.angle)<0.3f){ s.alive=false; player.health-=10; }
    }
    for(auto& e: enemies){
        if(e.z<=1.2f){
            if(e.type==2){ if(angDist(player.angle,e.angle)<e.span/2) player.health-=20; }
            else if(angDist(player.angle,e.angle)<0.35f) player.health-=15;
            e.alive=false;
        }
    }
    for(auto& p: projectiles){
        for(auto& e: enemies){
            if(e.alive && angDist(p.angle,e.angle)<0.35f && fabs(p.z-e.z)<2.5f){
                e.hp--; p.alive=false;
                if(e.hp<=0){ e.alive=false; score += 100*(player.mult>0?2:1); }
                break;
            }
        }
    }
    for(auto& pwr: powerups){
        if(pwr.z<=1.2f && angDist(player.angle,pwr.angle)<0.35f){ applyPowerup(pwr.kind); pwr.alive=false; }
    }
    enemies.erase(std::remove_if(enemies.begin(),enemies.end(),[](auto& e){return !e.alive||e.z<=0;}), enemies.end());
    enemyShots.erase(std::remove_if(enemyShots.begin(),enemyShots.end(),[](auto& e){return !e.alive;}), enemyShots.end());
    projectiles.erase(std::remove_if(projectiles.begin(),projectiles.end(),[](auto& e){return !e.alive;}), projectiles.end());
    jumps.erase(std::remove_if(jumps.begin(),jumps.end(),[](auto& e){return !e.alive||e.z<=0;}), jumps.end());
    powerups.erase(std::remove_if(powerups.begin(),powerups.end(),[](auto& e){return !e.alive||e.z<=0;}), powerups.end());
    if(player.health<=0) state=GameState::GameOver;
    if(viewNotice>0) viewNotice-=dt;
}

void Game::render(float dt){
    renderer.begin();
    ViewTransform vt; vt.rotation = firstPerson? -player.angle : 0;
    renderer.drawBackground(dt);
    renderer.drawTube(dt, beatTimer, vt);
    renderer.drawEntities(enemies, enemyShots, projectiles, powerups, jumps, vt, !firstPerson, player);
    renderer.drawPlayer(player, beatTimer, firstPerson);
    renderer.drawHUD(player, score, forwardSpeed, firstPerson?"FP":"Orbit", "", viewNotice);
    renderer.end();
}

void Game::run(){
    bool running=true;
    Uint32 last=SDL_GetTicks();
    while(running && state!=GameState::GameOver){
        SDL_Event e;
        while(SDL_PollEvent(&e)) handleEvent(e);
        Uint32 now=SDL_GetTicks();
        float dt = (now-last)/1000.f; last=now;
        update(std::min(dt,0.033f));
        render(std::min(dt,0.033f));
    }
}
