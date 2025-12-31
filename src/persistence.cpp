#include "persistence.h"
#include <fstream>
#include <chrono>
#include <ctime>

namespace fs = std::filesystem;
namespace persistence {

static std::string escape(const std::string& s){
    std::string out=""; out.reserve(s.size()+2); out.push_back('"');
    for(char c: s){
        if(c=='"'||c=='\\') out.push_back('\\');
        out.push_back(c);
    }
    out.push_back('"'); return out;
}
static bool writeText(const fs::path& p, const std::string& txt){
    std::ofstream f(p, std::ios::binary); if(!f) return false; f<<txt; return true;
}
static std::string readText(const fs::path& p){
    std::ifstream f(p, std::ios::binary); if(!f) return {};
    return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}
static std::string findValue(const std::string& src, const std::string& key){
    auto pos = src.find("\""+key+"\"");
    if(pos==std::string::npos) return "";
    pos = src.find(':', pos); if(pos==std::string::npos) return "";
    pos++;
    while(pos<src.size() && (src[pos]==' '||src[pos]=='\n')) pos++;
    if(pos>=src.size()) return "";
    if(src[pos]=='"'){
        size_t end = src.find('"', pos+1);
        if(end==std::string::npos) return "";
        return src.substr(pos+1, end-pos-1);
    }else{
        size_t end=pos;
        while(end<src.size() && (isdigit(src[end])||src[end]=='.'||src[end]=='-')) end++;
        return src.substr(pos,end-pos);
    }
}

void ensureUserDirs(){
    fs::create_directories(kProfilesDir);
    fs::create_directories(kPlaylistsDir);
    fs::create_directories(kChartsDir);
}

std::string newId(){
    auto t = std::chrono::high_resolution_clock::now().time_since_epoch().count();
    return std::to_string((uint64_t)t);
}

std::string nowString(){
    auto now = std::chrono::system_clock::now();
    std::time_t tt = std::chrono::system_clock::to_time_t(now);
    char buf[64];
#if defined(_WIN32)
    ctime_s(buf,sizeof(buf), &tt);
#else
    std::strftime(buf,sizeof(buf),"%Y-%m-%d %H:%M:%S", std::localtime(&tt));
#endif
    std::string s(buf); if(!s.empty() && s.back()=='\n') s.pop_back(); return s;
}

static fs::path profilePath(const std::string& id){ return kProfilesDir / (id + ".json"); }
static fs::path playlistPath(const std::string& id){ return kPlaylistsDir / (id + ".json"); }

bool saveProfile(const Profile& p){
    std::string j="{\"schema\":1";
    j+=",\"id\":"+escape(p.id);
    j+=",\"displayName\":"+escape(p.displayName);
    j+=",\"createdAt\":"+escape(p.createdAt);
    auto s=p.stats;
    j+=",\"stats\":{\"totalRuns\":"+std::to_string(s.totalRuns);
    j+=",\"totalScore\":"+std::to_string(s.totalScore);
    j+=",\"bestScore\":"+std::to_string(s.bestScore);
    j+=",\"totalTime\":"+std::to_string((int)s.totalTime);
    j+=",\"totalKills\":"+std::to_string(s.totalKills);
    j+=",\"totalDeaths\":"+std::to_string(s.totalDeaths);
    j+=",\"accuracyAccum\":"+std::to_string((int)s.accuracyAccum);
    j+=",\"accuracySamples\":"+std::to_string(s.accuracySamples);
    j+="}}";
    return writeText(profilePath(p.id), j);
}

std::vector<Profile> loadProfiles(){
    std::vector<Profile> out;
    ensureUserDirs();
    for(auto& p: fs::directory_iterator(kProfilesDir)){
        if(!p.is_regular_file()) continue;
        auto txt = readText(p.path());
        Profile pf;
        pf.id = findValue(txt,"id");
        pf.displayName = findValue(txt,"displayName");
        pf.createdAt = findValue(txt,"createdAt");
        pf.stats.totalRuns = std::stoi(findValue(txt,"totalRuns"));
        pf.stats.totalScore = std::stoi(findValue(txt,"totalScore"));
        pf.stats.bestScore = std::stoi(findValue(txt,"bestScore"));
        pf.stats.totalTime = std::stof(findValue(txt,"totalTime"));
        pf.stats.totalKills = std::stoi(findValue(txt,"totalKills"));
        pf.stats.totalDeaths = std::stoi(findValue(txt,"totalDeaths"));
        pf.stats.accuracyAccum = std::stof(findValue(txt,"accuracyAccum"));
        pf.stats.accuracySamples = std::stoi(findValue(txt,"accuracySamples"));
        out.push_back(pf);
    }
    return out;
}

bool deleteProfile(const std::string& id){
    return fs::remove(profilePath(id));
}

std::optional<Profile> loadProfile(const std::string& id){
    auto txt = readText(profilePath(id));
    if(txt.empty()) return std::nullopt;
    Profile pf;
    pf.id = findValue(txt,"id");
    pf.displayName = findValue(txt,"displayName");
    pf.createdAt = findValue(txt,"createdAt");
    pf.stats.totalRuns = std::stoi(findValue(txt,"totalRuns"));
    pf.stats.totalScore = std::stoi(findValue(txt,"totalScore"));
    pf.stats.bestScore = std::stoi(findValue(txt,"bestScore"));
    pf.stats.totalTime = std::stof(findValue(txt,"totalTime"));
    pf.stats.totalKills = std::stoi(findValue(txt,"totalKills"));
    pf.stats.totalDeaths = std::stoi(findValue(txt,"totalDeaths"));
    pf.stats.accuracyAccum = std::stof(findValue(txt,"accuracyAccum"));
    pf.stats.accuracySamples = std::stoi(findValue(txt,"accuracySamples"));
    return pf;
}

bool savePlaylist(const Playlist& pl){
    std::string j="{\"schema\":1";
    j+=",\"id\":"+escape(pl.id);
    j+=",\"owner\":"+escape(pl.owner);
    j+=",\"name\":"+escape(pl.name);
    j+=",\"entries\":[";
    for(size_t i=0;i<pl.entries.size();++i){
        const auto& e=pl.entries[i];
        j+="{\"entryType\":"+escape(e.entryType)+",\"path\":"+escape(e.path)+",\"difficulty\":"+escape(e.difficulty)+",\"notes\":"+escape(e.notes)+"}";
        if(i+1<pl.entries.size()) j+=",";
    }
    j+="]}";
    return writeText(playlistPath(pl.id), j);
}

std::vector<Playlist> loadPlaylists(const std::string& owner){
    std::vector<Playlist> out;
    ensureUserDirs();
    for(auto& p: fs::directory_iterator(kPlaylistsDir)){
        if(!p.is_regular_file()) continue;
        auto txt=readText(p.path());
        auto own = findValue(txt,"owner");
        if(own!=owner) continue;
        Playlist pl; pl.id=findValue(txt,"id"); pl.owner=own; pl.name=findValue(txt,"name");
        size_t pos = txt.find("\"entries\"");
        if(pos!=std::string::npos){
            pos = txt.find('[', pos);
            while(pos!=std::string::npos){
                pos = txt.find('{', pos);
                if(pos==std::string::npos) break;
                size_t end = txt.find('}', pos);
                if(end==std::string::npos) break;
                std::string block = txt.substr(pos, end-pos+1);
                PlaylistEntry e;
                e.entryType = findValue(block,"entryType");
                e.path = findValue(block,"path");
                e.difficulty = findValue(block,"difficulty");
                e.notes = findValue(block,"notes");
                pl.entries.push_back(e);
                pos = end+1;
            }
        }
        out.push_back(pl);
    }
    return out;
}

std::optional<Playlist> loadPlaylist(const std::string& id){
    auto txt = readText(playlistPath(id));
    if(txt.empty()) return std::nullopt;
    Playlist pl; pl.id=findValue(txt,"id"); pl.owner=findValue(txt,"owner"); pl.name=findValue(txt,"name");
    size_t pos = txt.find("\"entries\"");
    if(pos!=std::string::npos){
        pos = txt.find('[', pos);
        while(pos!=std::string::npos){
            pos = txt.find('{', pos);
            if(pos==std::string::npos) break;
            size_t end = txt.find('}', pos);
            if(end==std::string::npos) break;
            std::string block = txt.substr(pos, end-pos+1);
            PlaylistEntry e;
            e.entryType = findValue(block,"entryType");
            e.path = findValue(block,"path");
            e.difficulty = findValue(block,"difficulty");
            e.notes = findValue(block,"notes");
            pl.entries.push_back(e);
            pos = end+1;
        }
    }
    return pl;
}

bool deletePlaylist(const std::string& id){
    return fs::remove(playlistPath(id));
}

Settings loadSettings(){
    ensureUserDirs();
    auto txt = readText(kSettingsFile);
    Settings s;
    if(txt.empty()) return s;
    auto iv=[&](const std::string& k,int def){ auto v=findValue(txt,k); return v.empty()?def:std::stoi(v); };
    auto bv=[&](const std::string& k,bool def){ auto v=findValue(txt,k); if(v=="true"||v=="1") return true; if(v=="false"||v=="0") return false; return def; };
    auto sv=[&](const std::string& k,const std::string& def){ auto v=findValue(txt,k); return v.empty()?def:v; };
    s.schema=iv("schema",1);
    s.masterVol=iv("masterVol",s.masterVol);
    s.sfxVol=iv("sfxVol",s.sfxVol);
    s.musicVol=iv("musicVol",s.musicVol);
    s.fullscreen=bv("fullscreen",s.fullscreen);
    s.width=iv("width",s.width);
    s.height=iv("height",s.height);
    s.vsync=bv("vsync",s.vsync);
    s.defaultDifficulty=sv("defaultDifficulty",s.defaultDifficulty);
    s.defaultView=sv("defaultView",s.defaultView);
    s.scanline=iv("scanline",s.scanline);
    return s;
}

bool saveSettings(const Settings& s){
    std::string j="{\"schema\":1";
    j+=",\"masterVol\":"+std::to_string(s.masterVol);
    j+=",\"sfxVol\":"+std::to_string(s.sfxVol);
    j+=",\"musicVol\":"+std::to_string(s.musicVol);
    j+=",\"fullscreen\":"+(s.fullscreen?"true":"false");
    j+=",\"width\":"+std::to_string(s.width);
    j+=",\"height\":"+std::to_string(s.height);
    j+=",\"vsync\":"+(s.vsync?"true":"false");
    j+=",\"defaultDifficulty\":"+escape(s.defaultDifficulty);
    j+=",\"defaultView\":"+escape(s.defaultView);
    j+=",\"scanline\":"+std::to_string(s.scanline);
    j+="}";
    return writeText(kSettingsFile,j);
}

} // namespace persistence
