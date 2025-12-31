#pragma once
#include <vector>
#include <string>
#include "utils.h"

struct Projectile { float angle; float z; float speed; bool alive=true; };
struct Enemy { float angle; float z; float span=0; int type=0; int hp=1; float timer=0; bool alive=true; };
struct Powerup { float angle; float z; std::string kind; bool alive=true; };
struct JumpObstacle { float angle; float z; float span; bool alive=true; };

struct Player {
    float angle=0;
    float angVel=0;
    float health=100;
    float invuln=0;
    float cooldown=0;
    float combo=1;
    float comboTimer=0;
    bool jumping=false;
    float jumpT=0;
    float jumpDur=0.45f;
    bool shield=false; int shieldHits=0;
    float weapon=0;
    float spread=0;
    float ring=0;
    float mult=0;
};
