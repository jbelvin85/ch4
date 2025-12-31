#pragma once
#include <string>
#include <vector>
#include <filesystem>
#include <optional>
#include "utils.h"

namespace persistence {

inline const std::filesystem::path kUserRoot{"userdata"};
inline const std::filesystem::path kProfilesDir = kUserRoot / "profiles";
inline const std::filesystem::path kPlaylistsDir = kUserRoot / "playlists";
inline const std::filesystem::path kChartsDir = kUserRoot / "charts_cache";
inline const std::filesystem::path kSettingsFile = kUserRoot / "settings.json";

struct ProfileStats {
    int totalRuns=0;
    int totalScore=0;
    int bestScore=0;
    float totalTime=0;
    int totalKills=0;
    int totalDeaths=0;
    float accuracyAccum=0;
    int accuracySamples=0;
};

struct Profile {
    std::string id;
    std::string displayName;
    std::string createdAt;
    ProfileStats stats;
};

struct PlaylistEntry {
    std::string entryType; // audio/chart
    std::string path;
    std::string difficulty="normal";
    std::string notes;
};

struct Playlist {
    std::string id;
    std::string owner;
    std::string name;
    std::vector<PlaylistEntry> entries;
};

struct Settings {
    int schema=1;
    int masterVol=80;
    int sfxVol=80;
    int musicVol=80;
    bool fullscreen=false;
    int width=1280;
    int height=720;
    bool vsync=true;
    std::string defaultDifficulty="normal";
    std::string defaultView="first";
    int scanline=50;
};

void ensureUserDirs();

std::vector<Profile> loadProfiles();
bool saveProfile(const Profile& p);
bool deleteProfile(const std::string& id);
std::optional<Profile> loadProfile(const std::string& id);

std::vector<Playlist> loadPlaylists(const std::string& owner);
bool savePlaylist(const Playlist& pl);
bool deletePlaylist(const std::string& id);
std::optional<Playlist> loadPlaylist(const std::string& id);

Settings loadSettings();
bool saveSettings(const Settings& s);

std::string newId();
std::string nowString();

} // namespace persistence
