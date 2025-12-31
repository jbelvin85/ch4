#pragma once
#include <vector>
#include <string>
#include "analyzer.h"
#include "utils.h"

enum class EventType { Jump, Enemy, Barrier, Powerup, Drop };

struct Event {
    double t;
    EventType type;
    float angle=0;
    float span=0;
    int enemyType=0; // 0 drone,1 turret
    std::string power;
};

struct Chart {
    std::vector<Event> events;
    uint32_t seed=1;
    std::string difficulty="normal";
    std::string trackName="Imported";
    float bpm=140.f;
    float duration=0;
};

class ChartGenerator {
    public:
    Chart generate(const AnalysisResult& analysis, uint32_t seed, const std::string& diff);
};
