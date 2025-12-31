#pragma once
#include <vector>
#include <string>
#include <cstdint>
#include <SDL.h>

struct AudioBuffer {
    std::vector<float> samples; // mono
    int sampleRate = 44100;
};

class AudioSystem {
public:
    AudioSystem();
    ~AudioSystem();
    bool init(int sampleRate=44100);
    void shutdown();
    bool loadWav(const std::string& path, AudioBuffer& out);
    bool loadOgg(const std::string& path, AudioBuffer& out);
    bool play(const AudioBuffer& buf, bool loop=false);
    void stop();
    void setVolume(float v);
    float getVolume() const { return volume; }
    bool isMuted() const { return muted; }
    void toggleMute();
private:
    SDL_AudioDeviceID device = 0;
    float volume = 0.6f;
    bool muted = false;
};
