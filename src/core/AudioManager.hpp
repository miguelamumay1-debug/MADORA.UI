#pragma once
#include <SDL2/SDL_mixer.h>
#include <string>
#include <unordered_map>

namespace madora {

class AudioManager {
public:
    bool init(const std::string& assetsRoot) {
        if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 1024) < 0) {
            return false;
        }
        Mix_AllocateChannels(16);

        loadSfx("move",    assetsRoot + "/sounds/move.wav");
        loadSfx("select",  assetsRoot + "/sounds/select.wav");
        loadSfx("back",    assetsRoot + "/sounds/back.wav");
        loadSfx("open",    assetsRoot + "/sounds/open.wav");
        loadSfx("startup", assetsRoot + "/sounds/startup.wav");
        loadSfx("error",   assetsRoot + "/sounds/error.wav");

        bgm_ = Mix_LoadMUS((assetsRoot + "/music/bgm.mp3").c_str());
        initialized_ = true;
        return true;
    }

    void shutdown() {
        if (!initialized_) return;
        for (auto& kv : sfx_) {
            if (kv.second) Mix_FreeChunk(kv.second);
        }
        sfx_.clear();
        if (bgm_) {
            Mix_HaltMusic();
            Mix_FreeMusic(bgm_);
            bgm_ = nullptr;
        }
        Mix_CloseAudio();
        initialized_ = false;
    }

    void startBgm() {
        if (bgm_ && bgmEnabled_ && !Mix_PlayingMusic()) {
            Mix_FadeInMusic(bgm_, -1, 1200);
        }
    }

    void pauseBgm() {
        if (Mix_PlayingMusic()) Mix_FadeOutMusic(300);
    }

    void resumeBgm() {
        if (bgm_ && bgmEnabled_) Mix_FadeInMusic(bgm_, -1, 600);
    }

    void setBgmEnabled(bool enabled) {
        bgmEnabled_ = enabled;
        if (!enabled) pauseBgm();
        else startBgm();
    }

    void setSfxEnabled(bool enabled) { sfxEnabled_ = enabled; }

    void setMasterVolume(int percent) {
        int vol = (percent * MIX_MAX_VOLUME) / 100;
        Mix_VolumeMusic(vol / 2); // Keep BGM warm and below SFX
        Mix_Volume(-1, vol);
    }

    void play(const std::string& name) {
        if (!initialized_ || !sfxEnabled_) return;
        auto it = sfx_.find(name);
        if (it != sfx_.end() && it->second) {
            Mix_PlayChannel(-1, it->second, 0);
        }
    }

private:
    void loadSfx(const std::string& name, const std::string& path) {
        Mix_Chunk* chunk = Mix_LoadWAV(path.c_str());
        if (chunk) sfx_[name] = chunk;
    }

    bool initialized_ = false;
    bool bgmEnabled_ = true;
    bool sfxEnabled_ = true;
    Mix_Music* bgm_ = nullptr;
    std::unordered_map<std::string, Mix_Chunk*> sfx_;
};

} // namespace madora
