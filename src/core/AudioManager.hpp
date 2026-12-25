#pragma once
#include <SDL2/SDL_mixer.h>
#include <string>
#include <vector>
#include <unordered_map>
#include <cctype>
#include <filesystem>
#include <algorithm>

namespace fs = std::filesystem;

namespace madora {

struct MusicTrack {
    std::string title;
    std::string path;
};

class AudioManager {
public:
    std::vector<MusicTrack> tracks;
    int currentTrackIdx = 0;
    bool isPaused = false;
    bool bgmInGames = true;

    bool init(const std::string& assetsRoot, const std::string& romsRoot = "/roms") {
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

        scanTracks(assetsRoot, romsRoot);
        if (!tracks.empty()) {
            if (currentTrackIdx < 0 || currentTrackIdx >= (int)tracks.size()) currentTrackIdx = 0;
            bgm_ = Mix_LoadMUS(tracks[currentTrackIdx].path.c_str());
        }
        initialized_ = true;
        return true;
    }

    void scanTracks(const std::string& assetsRoot, const std::string& romsRoot) {
        tracks.clear();
        std::vector<std::string> dirs = {
            assetsRoot + "/music",
            romsRoot + "/madora/music",
            romsRoot + "/madora/media",
            "/roms/madora/music",
            "/roms2/madora/music"
        };
        for (const auto& d : dirs) {
            if (!fs::exists(d) || !fs::is_directory(d)) continue;
            for (const auto& e : fs::directory_iterator(d)) {
                if (!e.is_regular_file()) continue;
                std::string ext = e.path().extension().string();
                std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
                if (ext == ".mp3" || ext == ".ogg" || ext == ".wav" || ext == ".flac" ||
                    ext == ".m4a" || ext == ".aac" || ext == ".mid" || ext == ".mod") {
                    std::string p = e.path().string();
                    bool dup = false;
                    for (const auto& t : tracks) if (t.path == p) { dup = true; break; }
                    if (!dup) tracks.push_back({e.path().stem().string(), p});
                }
            }
        }
        std::stable_sort(tracks.begin(), tracks.end(), [](const MusicTrack& a, const MusicTrack& b) {
            std::string left = a.title, right = b.title;
            std::transform(left.begin(), left.end(), left.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            std::transform(right.begin(), right.end(), right.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return left < right;
        });
        auto suppliedTheme = std::find_if(tracks.begin(), tracks.end(), [](const MusicTrack& track) {
            std::string title = track.title;
            std::transform(title.begin(), title.end(), title.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return title == "digital dreams";
        });
        if (suppliedTheme != tracks.end()) std::rotate(tracks.begin(), suppliedTheme, suppliedTheme + 1);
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
        if (bgm_ && bgmEnabled_ && !isPaused && !Mix_PlayingMusic()) {
            Mix_FadeInMusic(bgm_, -1, 1000);
        }
    }

    void pauseBgm() {
        if (Mix_PlayingMusic()) Mix_FadeOutMusic(250);
    }

    void resumeBgm() {
        if (bgm_ && bgmEnabled_ && !isPaused) Mix_FadeInMusic(bgm_, -1, 500);
    }

    void togglePlayPause() {
        isPaused = !isPaused;
        if (isPaused) {
            Mix_PauseMusic();
            stopExternalBgMusic();
        } else {
            if (Mix_PausedMusic()) Mix_ResumeMusic();
            else startBgm();
        }
    }

    void playTrack(int idx) {
        if (tracks.empty()) return;
        currentTrackIdx = (idx + (int)tracks.size()) % (int)tracks.size();
        isPaused = false;
        if (bgm_) {
            Mix_HaltMusic();
            Mix_FreeMusic(bgm_);
            bgm_ = nullptr;
        }
        bgm_ = Mix_LoadMUS(tracks[currentTrackIdx].path.c_str());
        if (bgm_ && bgmEnabled_) {
            Mix_FadeInMusic(bgm_, -1, 400);
        }
    }

    void startExternalBgMusic() {
#ifdef __linux__
        if (!bgmEnabled_ || !bgmInGames || isPaused || tracks.empty()) return;
        std::string track = tracks[currentTrackIdx].path;
        std::string cmd =
            "(if command -v mpg123 >/dev/null 2>&1; then "
            "  exec -a madora_bgm_loop mpg123 -q --loop -1 \"" + track + "\"; "
            "elif command -v ffplay >/dev/null 2>&1; then "
            "  exec -a madora_bgm_loop ffplay -nodisp -autoexit -loop 0 -loglevel quiet \"" + track + "\"; "
            "fi) >/dev/null 2>&1 &";
        std::system(cmd.c_str());
#endif
    }

    void stopExternalBgMusic() {
#ifdef __linux__
        std::system("pkill -f madora_bgm_loop >/dev/null 2>&1 || true");
#endif
    }

    void setBgmEnabled(bool enabled) {
        bgmEnabled_ = enabled;
        if (!enabled) { pauseBgm(); stopExternalBgMusic(); }
        else { isPaused = false; startBgm(); }
    }

    bool isBgmEnabled() const { return bgmEnabled_; }
    void setSfxEnabled(bool enabled) { sfxEnabled_ = enabled; }

    void setMasterVolume(int percent) {
        int vol = (percent * MIX_MAX_VOLUME) / 100;
        Mix_VolumeMusic(vol / 2);
        Mix_Volume(-1, vol);
    }

    void play(const std::string& name) {
        if (!initialized_ || !sfxEnabled_) return;
        auto it = sfx_.find(name);
        if (it != sfx_.end() && it->second) {
            if (name == "move") {
                const Uint32 now = SDL_GetTicks();
                if (now - lastMoveTick_ < 36) return;
                lastMoveTick_ = now;
            }
            const int attackMs = name == "move" ? 7 : 14;
            Mix_FadeInChannel(-1, it->second, 0, attackMs);
        }
    }

private:
    void loadSfx(const std::string& name, const std::string& path) {
        Mix_Chunk* chunk = Mix_LoadWAV(path.c_str());
        if (chunk) {
            const int percent = name == "move" ? 48 : (name == "startup" ? 58 : 68);
            Mix_VolumeChunk(chunk, (percent * MIX_MAX_VOLUME) / 100);
            sfx_[name] = chunk;
        }
    }

    bool initialized_ = false;
    bool bgmEnabled_ = true;
    bool sfxEnabled_ = true;
    Uint32 lastMoveTick_ = 0;
    Mix_Music* bgm_ = nullptr;
    std::unordered_map<std::string, Mix_Chunk*> sfx_;
};

} // namespace madora
