#include "analyzer.h"
#include "utils.h"
#include "../third_party/kissfft.h"
#include <cmath>
#include <algorithm>
#include <vector>

static void hann(std::vector<float>& w){
    int n=w.size();
    for(int i=0;i<n;i++) w[i]=0.5f*(1-std::cos(2*PI_F*i/(n-1)));
}

AnalysisResult Analyzer::analyze(const AudioBuffer& buf){
    AnalysisResult res;
    const int win=2048;
    const int hop=512;
    const int bins=win/2;
    kiss_fft_cfg* cfg = kiss_fft_alloc(win);
    std::vector<float> window(win,0); hann(window);
    std::vector<float> prev(bins,0);
    int frames = (int)(buf.samples.size() - win)/hop;
    res.frames.reserve(frames);
    for(int f=0; f<frames; ++f){
        int off = f*hop;
        std::vector<kiss_fft_cpx> fin(win), fout(win);
        for(int i=0;i<win;i++){ float s = buf.samples[off+i]*window[i]; fin[i].r=s; fin[i].i=0; }
        kiss_fft(cfg, fin.data(), fout.data());
        std::vector<float> mag(bins);
        for(int i=0;i<bins;i++){
            mag[i]= sqrtf(fout[i].r*fout[i].r + fout[i].i*fout[i].i);
        }
        float binHz = buf.sampleRate/(float)win;
        auto band = [&](float a,float b){
            int ia= (int)(a/binHz); int ib=(int)(b/binHz); ib=std::min(ib,bins-1);
            float s=0; int c=0;
            for(int k=ia;k<=ib;k++){ s+=mag[k]; c++; }
            return c? s/c:0;
        };
        float low=band(20,150), mid=band(150,2000), high=band(2000,8000);
        float rms=0; for(int i=0;i<win;i++) rms+=fin[i].r*fin[i].r; rms=sqrtf(rms/win);
        float flux=0; for(int k=0;k<bins;k++){ float d=mag[k]-prev[k]; if(d>0) flux+=d; prev[k]=mag[k]; }
        float t = off/(float)buf.sampleRate;
        res.frames.push_back({t,low,mid,high,rms,flux});
    }
    auto norm=[&](auto getter){
        float mn=1e9,mx=-1e9;
        for(auto& fr:res.frames){ float v=getter(fr); mn=std::min(mn,v); mx=std::max(mx,v); }
        float range = mx-mn; if(range<1e-6f) range=1;
        for(auto& fr:res.frames){ float &v = getter(fr); v=(v-mn)/range; }
    };
    norm([&](FeatureFrame& f)->float&{return f.low;});
    norm([&](FeatureFrame& f)->float&{return f.mid;});
    norm([&](FeatureFrame& f)->float&{return f.high;});
    norm([&](FeatureFrame& f)->float&{return f.rms;});
    norm([&](FeatureFrame& f)->float&{return f.flux;});
    const int w=10;
    for(size_t i=0;i<res.frames.size();++i){
        float avg=0; int c=0;
        for(int j=(int)std::max<int>(0,i-w); j<(int)std::min(res.frames.size(), i+w); ++j){ avg+=res.frames[j].flux; c++; }
        avg/=c?c:1;
        if(res.frames[i].flux > avg + 0.1f){
            if(res.onsets.empty() || res.frames[i].t - res.onsets.back() > 0.08f)
                res.onsets.push_back(res.frames[i].t);
        }
    }
    res.duration = buf.samples.size()/(float)buf.sampleRate;
    if(res.onsets.size()>2){
        std::vector<float> iv;
        for(size_t i=1;i<res.onsets.size();++i) iv.push_back(res.onsets[i]-res.onsets[i-1]);
        std::vector<int> hist(200,0);
        for(float d:iv){ if(d<=0) continue; int bpm=(int)(60.f/d+0.5f); if(bpm>=80 && bpm<180) hist[bpm]++; }
        int best=140,count=0; for(int i=80;i<180;i++) if(hist[i]>count){count=hist[i];best=i;}
        res.bpm = (float)best;
    } else res.bpm=140.f;
    kiss_fft_free(cfg);
    return res;
}
