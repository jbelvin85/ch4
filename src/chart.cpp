#include "chart.h"
#include <algorithm>

Chart ChartGenerator::generate(const AnalysisResult& a, uint32_t seed, const std::string& diff){
    Chart c;
    c.seed=seed; c.difficulty=diff; c.bpm=a.bpm; c.duration=a.duration;
    XorShift32 rng(seed);
    float quiet = diff=="easy"?0.35f:0.25f;
    float dropTimer=0;
    for(const auto& f: a.frames){
        bool strongLow = f.low>0.65f;
        bool strongMid = f.mid>0.55f;
        bool strongHigh = f.high>0.5f || f.flux>0.65f;
        if(strongLow){
            c.events.push_back({f.t, EventType::Jump, rng.range(0,TWO_PI_F), 0.6f});
        }
        if(strongMid){
            int et = rng.nextF()>0.5f?1:0;
            c.events.push_back({f.t, EventType::Enemy, rng.range(0,TWO_PI_F), 0, et});
        }
        if(strongHigh){
            c.events.push_back({f.t, EventType::Barrier, rng.range(0,TWO_PI_F), 0.7f + rng.nextF()*0.6f});
        }
        if(f.rms < quiet && rng.nextF()>0.7f){
            c.events.push_back({f.t, EventType::Powerup, rng.range(0,TWO_PI_F),0,0, rng.nextF()>0.5f?"shield":"spread"});
        }
        if(f.rms>0.8f && f.t - dropTimer > 6){
            c.events.push_back({f.t, EventType::Drop, 0});
            dropTimer=f.t;
        }
    }
    std::sort(c.events.begin(), c.events.end(), [](const Event& a, const Event& b){ return a.t<b.t; });
    return c;
}
