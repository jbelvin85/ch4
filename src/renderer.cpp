#include "renderer.h"
#include <cmath>
#include <cstdlib>

static SDL_Color colBg{5,6,20,255};
static SDL_Color colCyan{82,226,255,255};
static SDL_Color colMag{255,60,172,255};
static SDL_Color colYellow{245,233,96,255};
static SDL_Color colHud{200,231,255,255};

bool Renderer::init(){
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_TIMER)!=0){
        SDL_Log("SDL video init failed: %s", SDL_GetError());
        return false;
    }
    window = SDL_CreateWindow("SynthTube", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w,h, SDL_WINDOW_SHOWN);
    renderer = SDL_CreateRenderer(window,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);
    if(!renderer) return false;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    return true;
}
void Renderer::shutdown(){
    if(renderer) SDL_DestroyRenderer(renderer);
    if(window) SDL_DestroyWindow(window);
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
}
void Renderer::begin(){
    SDL_SetRenderDrawColor(renderer,colBg.r,colBg.g,colBg.b,255);
    SDL_RenderClear(renderer);
}
void Renderer::end(){ SDL_RenderPresent(renderer); }

void Renderer::drawBackground(float dt){
    (void)dt;
    SDL_SetRenderDrawColor(renderer, colCyan.r,colCyan.g,colCyan.b,40);
    for(int i=0;i<60;i++){
        int x = rand()%w;
        int y = rand()%h;
        SDL_RenderDrawPoint(renderer,x,y);
    }
}

void Renderer::drawTube(float dt, float beatTime, const ViewTransform& vt){
    (void)beatTime;
    ringOffset += dt*10;
    float cx=w/2.f, cy=h/2.f;
    SDL_SetRenderDrawColor(renderer,colCyan.r,colCyan.g,colCyan.b,120);
    for(int i=0;i<14;i++){
        float z = i*3 - fmod(ringOffset,3.f);
        float R = (std::min(w,h)*0.38f)/(1+z*0.12f);
        SDL_Rect r{(int)(cx-R),(int)(cy-R*0.75f),(int)(R*2),(int)(R*1.5f)};
        SDL_RenderDrawRect(renderer,&r);
    }
    SDL_SetRenderDrawColor(renderer,120,80,255,100);
    for(int i=0;i<20;i++){
        float ang = i/20.f*TWO_PI_F + ringOffset*0.2f + vt.rotation;
        float x = cx + cosf(ang)*w;
        float y = cy + sinf(ang)*h*0.75f;
        SDL_RenderDrawLine(renderer,(int)cx,(int)cy,(int)x,(int)y);
    }
}

static void drawCircle(SDL_Renderer* r,int cx,int cy,int rad, SDL_Color c){
    SDL_SetRenderDrawColor(r,c.r,c.g,c.b,c.a);
    for(int a=0;a<360;a++){
        int x = (int)(cx + cos(a*PI_F/180.f)*rad);
        int y = (int)(cy + sin(a*PI_F/180.f)*rad);
        SDL_RenderDrawPoint(r,x,y);
    }
}

void Renderer::drawEntities(const std::vector<Enemy>& enemies, const std::vector<Projectile>& shots,
                      const std::vector<Projectile>& projPlayer,
                      const std::vector<Powerup>& powerups,
                      const std::vector<JumpObstacle>& jumps,
                      const ViewTransform& vt, bool orbitView, const Player& player){
    (void)orbitView; (void)player;
    float cx=w/2.f, cy=h/2.f;
    auto project=[&](float ang,float z){
        float R = (std::min(w,h)*0.38f)/(1+z*0.12f);
        float a = ang + vt.rotation;
        float x = cx + cosf(a)*R;
        float y = cy + sinf(a)*R*0.75f;
        return std::pair<int,int>((int)x,(int)y);
    };
    SDL_SetRenderDrawColor(renderer,colYellow.r,colYellow.g,colYellow.b,200);
    for(auto& j: jumps){
        auto p = project(j.angle,j.z);
        SDL_RenderDrawLine(renderer, (int)cx, (int)cy, p.first, p.second);
    }
    for(auto& e: enemies){
        auto p = project(e.angle,e.z);
        SDL_Color c = e.type==0? colCyan : colMag;
        drawCircle(renderer,p.first,p.second,12,c);
    }
    for(auto& pwr: powerups){
        auto p = project(pwr.angle,pwr.z);
        drawCircle(renderer,p.first,p.second,10,colCyan);
    }
    SDL_SetRenderDrawColor(renderer,colYellow.r,colYellow.g,colYellow.b,255);
    for(auto& s: shots){ auto p=project(s.angle,s.z); drawCircle(renderer,p.first,p.second,4,colYellow); }
    SDL_SetRenderDrawColor(renderer,colCyan.r,colCyan.g,colCyan.b,255);
    for(auto& s: projPlayer){ auto p=project(s.angle,s.z); drawCircle(renderer,p.first,p.second,5,colCyan); }
}

void Renderer::drawPlayer(const Player& p, float beatTime, bool fpView){
    (void)beatTime;
    float cx=w/2.f, cy=h/2.f;
    if(fpView){
        SDL_Color c=colCyan;
        drawCircle(renderer,(int)cx,(int)cy,18,c);
        SDL_RenderDrawLine(renderer,(int)cx-10,(int)cy,(int)cx+10,(int)cy);
        SDL_RenderDrawLine(renderer,(int)cx,(int)cy-10,(int)cx,(int)cy+10);
    }else{
        float R = (std::min(w,h)*0.38f)/(1+0.5f*0.12f);
        float a = p.angle;
        int x = (int)(cx + cosf(a)*R);
        int y = (int)(cy + sinf(a)*R*0.75f);
        drawCircle(renderer,x,y,14,colCyan);
    }
}

void Renderer::drawHUD(const Player& p, float score, float speed, const std::string& viewText,
                 const std::string& stateText, float viewNoticeTimer){
    (void)stateText; (void)viewText;
    SDL_Rect bar{20,20,200,20};
    SDL_SetRenderDrawColor(renderer,100,100,100,120);
    SDL_RenderFillRect(renderer,&bar);
    SDL_SetRenderDrawColor(renderer,colCyan.r,colCyan.g,colCyan.b,200);
    SDL_Rect hp{20,20,(int)(200*(p.health/100.f)),20};
    SDL_RenderFillRect(renderer,&hp);
    SDL_SetRenderDrawColor(renderer,colHud.r,colHud.g,colHud.b,200);
    SDL_Rect srect{20,50, (int)std::min(300.f, score/10.f), 8}; SDL_RenderFillRect(renderer,&srect);
    SDL_Rect spreed{20,65,(int)(speed*5),6}; SDL_RenderFillRect(renderer,&spreed);
    if(viewNoticeTimer>0){
        SDL_Rect nt{400,20,200,20};
        SDL_SetRenderDrawColor(renderer,255,255,255,120);
        SDL_RenderFillRect(renderer,&nt);
    }
}
