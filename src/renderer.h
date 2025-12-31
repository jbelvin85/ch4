#pragma once
#include <SDL.h>
#include <vector>
#include <string>
#include "entities.h"
#include "utils.h"

struct ViewTransform {
    float rotation=0;
    float zoom=1;
    float shake=0;
};

class Renderer {
public:
    bool init();
    void shutdown();
    void begin();
    void end();
    void drawBackground(float dt);
    void drawTube(float dt, float beatTime, const ViewTransform& vt);
    void drawEntities(const std::vector<Enemy>& enemies, const std::vector<Projectile>& shots,
                      const std::vector<Projectile>& projPlayer,
                      const std::vector<Powerup>& powerups,
                      const std::vector<JumpObstacle>& jumps,
                      const ViewTransform& vt, bool orbitView, const Player& player);
    void drawPlayer(const Player& p, float beatTime, bool fpView);
    void drawHUD(const Player& p, float score, float speed, const std::string& viewText,
                 const std::string& stateText, float viewNoticeTimer);
    SDL_Renderer* sdlRenderer() { return renderer; }
private:
    SDL_Window* window=nullptr;
    SDL_Renderer* renderer=nullptr;
    int w=1280,h=720;
    float ringOffset=0;
};
