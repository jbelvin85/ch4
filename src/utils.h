#pragma once
#include <cmath>
#include <cstdint>
#include <vector>
#include <string>
#include <algorithm>
#include <filesystem>
#include <fstream>

constexpr float PI_F = 3.1415926535f;
constexpr float TWO_PI_F = 6.283185307f;

inline float wrapAngle(float a) {
    while (a < 0) a += TWO_PI_F;
    while (a >= TWO_PI_F) a -= TWO_PI_F;
    return a;
}
inline float angDist(float a, float b) {
    float d = fabsf(wrapAngle(a - b));
    return d > PI_F ? TWO_PI_F - d : d;
}
inline uint32_t fnv1a(const std::vector<float>& data) {
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < data.size(); i += 1000) {
        uint32_t v = (uint32_t)((data[i] + 1.5f) * 100000);
        h ^= v;
        h *= 16777619u;
    }
    return h;
}
struct XorShift32 {
    uint32_t state;
    explicit XorShift32(uint32_t s=1): state(s? s:1){}
    uint32_t nextU() {
        uint32_t x = state;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        return state = x;
    }
    float nextF() { return (nextU() & 0xFFFFFF) / float(0x1000000); }
    float range(float a,float b){ return a + (b-a)*nextF(); }
    int pick(const std::vector<int>& v){ return v[(size_t)(nextF()*v.size())%v.size()]; }
};

inline bool fileExists(const std::filesystem::path& p){
    std::error_code ec; return std::filesystem::exists(p, ec);
}

inline std::string readFileText(const std::filesystem::path& p){
    std::ifstream f(p, std::ios::binary);
    if(!f) return {};
    return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}

inline bool writeFileText(const std::filesystem::path& p, const std::string& txt){
    std::ofstream f(p, std::ios::binary);
    if(!f) return false;
    f<<txt;
    return true;
}
