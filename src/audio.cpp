#include "audio.h"
#include <SDL.h>
#include <cstdio>
#include <cstring>
#include <vector>
#include <algorithm>
extern "C" {
#include "../third_party/stb_vorbis.h"
}

AudioSystem::AudioSystem(){}
AudioSystem::~AudioSystem(){ shutdown(); }

bool AudioSystem::init(int sampleRate){
    if(SDL_InitSubSystem(SDL_INIT_AUDIO)!=0){
        SDL_Log("SDL audio init failed: %s", SDL_GetError());
        return false;
    }
    SDL_AudioSpec want{};
    want.freq = sampleRate;
    want.format = AUDIO_F32;
    want.channels = 1;
    want.samples = 4096;
    want.callback = nullptr;
    device = SDL_OpenAudioDevice(nullptr,0,&want,nullptr,0);
    if(!device){
        SDL_Log("OpenAudioDevice failed: %s", SDL_GetError());
        return false;
    }
    SDL_PauseAudioDevice(device,0);
    return true;
}

void AudioSystem::shutdown(){
    if(device){ SDL_CloseAudioDevice(device); device=0; }
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

bool AudioSystem::loadWav(const std::string& path, AudioBuffer& out){
    SDL_AudioSpec spec;
    Uint8* buf=nullptr; Uint32 len=0;
    if(!SDL_LoadWAV(path.c_str(), &spec, &buf, &len)){
        return false;
    }
    out.sampleRate = spec.freq;
    size_t frames = len / sizeof(float);
    out.samples.resize(frames);
    memcpy(out.samples.data(), buf, len);
    SDL_FreeWAV(buf);
    if(spec.channels>1){
        std::vector<float> mono(frames/spec.channels);
        for(size_t i=0;i<mono.size();++i){
            float s=0;
            for(int c=0;c<spec.channels;c++) s+= out.samples[i*spec.channels+c];
            mono[i]= s/spec.channels;
        }
        out.samples.swap(mono);
    }
    return true;
}

bool AudioSystem::loadOgg(const std::string& path, AudioBuffer& out){
    int chan=0; int rate=0;
    short* data=nullptr;
    int samples = stb_vorbis_decode_filename(path.c_str(), &chan, &rate, &data);
    if(samples<=0) return false;
    out.sampleRate = rate;
    out.samples.resize(samples);
    for(int i=0;i<samples;i++){
        float s=0;
        for(int c=0;c<chan;c++) s += data[i*chan + c];
        out.samples[i] = s / (chan*32768.0f);
    }
    free(data);
    return true;
}

bool AudioSystem::play(const AudioBuffer& buf, bool loop){
    (void)loop; // simple queue playback
    if(!device) return false;
    SDL_ClearQueuedAudio(device);
    std::vector<float> temp(buf.samples.size());
    float gain = muted?0.0f:volume;
    for(size_t i=0;i<buf.samples.size();++i) temp[i]=buf.samples[i]*gain;
    SDL_QueueAudio(device, temp.data(), temp.size()*sizeof(float));
    SDL_PauseAudioDevice(device,0);
    return true;
}
void AudioSystem::stop(){ if(device) SDL_ClearQueuedAudio(device); }
void AudioSystem::setVolume(float v){
    volume = std::max(0.f,std::min(1.f,v));
}
void AudioSystem::toggleMute(){
    muted=!muted;
}
