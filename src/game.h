#pragma once
#include <SDL.h>
#include <vector>
#include <string>
#include "audio.h"
#include "analyzer.h"
#include "chart.h"
#include "entities.h"
#include "renderer.h"
#include "persistence.h"
#include "ui.h"

enum class GameState {
    Title,
    ProfileSelect,
    ProfileCreate,
    ProfileDeleteConfirm,
    PlaylistList,
    PlaylistEdit,
    Settings,
    Loading,
    Analyzing,
    Ready,
    Playing,
    Paused,
    PostRun,
    PlaylistSummary,
    ErrorDialog,
    GameOver
};

class Game {
public:
    bool init(int argc, char** argv);
    void run();
    void shutdown();
private:
    void handleEvent(const SDL_Event& e);
    void update(float dt);
    void render(float dt);
    void spawnFromChart(float timeNow);
    void applyPowerup(const std::string& kind);
    void reset(bool reuseChart=false);
    void loadAudio(const std::string& path);
    void importChart(const std::string& path);
    void exportChart(const std::string& path);
private:
    Renderer renderer;
    AudioSystem audio;
    Analyzer analyzer;
    ChartGenerator chartGen;
    GameState state = GameState::Title;
    Chart chart;
    bool chartMode=false;
    size_t chartIndex=0;
    float chartTime=0;
    std::string difficulty="normal";
    AudioBuffer music;
    std::vector<Projectile> projectiles;
    std::vector<Projectile> enemyShots;
    std::vector<Enemy> enemies;
    std::vector<Powerup> powerups;
    std::vector<JumpObstacle> jumps;
    Player player;
    float forwardSpeed=10;
    float score=0;
    bool firstPerson=true;
    float viewNotice=0;
    float beatTimer=0;
    // UI/persistence
    persistence::Settings settings;
    std::vector<persistence::Profile> profiles;
    std::optional<persistence::Profile> activeProfile;
    std::vector<persistence::Playlist> playlists;
    std::optional<persistence::Playlist> activePlaylist;
    MenuList menu;
    TextInput textInput;
    Toast toast;
    int playlistCursor=0;
    bool playlistMode=false;
    int currentEntry=0;
    // stats
    int shotsFired=0;
    int shotsHit=0;
    int kills=0;
    int dmgTaken=0;
};
