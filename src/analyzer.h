#pragma once
#include <vector>
#include <string>
#include "audio.h"

struct FeatureFrame {
    float t;
    float low, mid, high;
    float rms;
    float flux;
};
struct AnalysisResult {
    std::vector<FeatureFrame> frames;
    std::vector<float> onsets;
    float bpm=140.f;
    float duration=0;
};

class Analyzer {
public:
    AnalysisResult analyze(const AudioBuffer& buf);
private:
    void fft(const std::vector<float>& in, int offset, int n, std::vector<float>& mag);
};
