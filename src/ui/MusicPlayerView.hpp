#pragma once
#include "DrawUtils.hpp"
#include "Animations.hpp"
#include "TextureCache.hpp"
#include "../core/AudioManager.hpp"
#include "../core/InputManager.hpp"
#include "../core/Types.hpp"
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <string>

namespace madora {

class MusicPlayerView {
public:
    PopupTransition anim;
    int selectedTrack = 0;

    void open(const AudioManager& audio) {
        selectedTrack = audio.currentTrackIdx;
        anim.open();
    }

    bool handleAction(NavAction act, AudioManager& audio, MadoraConfig& cfg, std::function<void()> onSave) {
        if (!anim.active || anim.closing) return false;
        int n = static_cast<int>(audio.tracks.size());

        switch (act) {
            case NavAction::Up:
                if (n > 0) selectedTrack = (selectedTrack - 1 + n) % n;
                audio.play("move");
                return true;
            case NavAction::Down:
                if (n > 0) selectedTrack = (selectedTrack + 1) % n;
                audio.play("move");
                return true;
            case NavAction::Left:
                if (n > 0) {
                    audio.playTrack(audio.currentTrackIdx - 1);
                    selectedTrack = audio.currentTrackIdx;
                }
                return true;
            case NavAction::Right:
                if (n > 0) {
                    audio.playTrack(audio.currentTrackIdx + 1);
                    selectedTrack = audio.currentTrackIdx;
                }
                return true;
            case NavAction::A:
                if (n > 0 && selectedTrack != audio.currentTrackIdx) {
                    audio.playTrack(selectedTrack);
                } else {
                    audio.togglePlayPause();
                }
                return true;
            case NavAction::Y:
                cfg.bgmInGames = !cfg.bgmInGames;
                audio.bgmInGames = cfg.bgmInGames;
                audio.play("select");
                if (onSave) onSave();
                return true;
            case NavAction::B:
                audio.play("back");
                anim.close();
                return false;
            default: break;
        }
        return true;
    }

    void render(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm,
                const ThemeColors& th, const AudioManager& audio, const MadoraConfig& cfg, const std::string& assetsRoot) {
        if (!anim.active) return;
        float a = anim.alpha();
        float s = anim.scale();
        int offsetY = static_cast<int>((1.0f - s) * 80.0f);

        GlassCache::drawBackdrop(r, th);
        drawText(r, fontLg, "Music Player", 32, 58 + offsetY, th.textPrimary, false, false, a);

        // Left: Now Playing Glass Card
        int lx = 32, ly = 106 + offsetY, lw = 236, lh = 310;
        GlassCache::drawGlass(r, lx, ly, lw, lh, 24, true, th, a);

        SDL_Texture* tex = texCache.get(r, assetsRoot + "/icons/glyph_music.png");
        if (tex) {
            SDL_SetTextureAlphaMod(tex, static_cast<Uint8>(255 * a));
            SDL_Rect dst{lx + (lw - 108) / 2, ly + 28, 108, 108};
            SDL_RenderCopy(r, tex, nullptr, &dst);
        }

        std::string nowName = audio.tracks.empty() ? "No music found" : audio.tracks[audio.currentTrackIdx].title;
        if (nowName.size() > 18) nowName = nowName.substr(0, 17) + ".";
        drawText(r, fontMd, nowName, lx + lw / 2, ly + 162, th.textPrimary, true, true, a);
        drawText(r, fontSm, audio.isPaused ? "PAUSED" : "PLAYING", lx + lw / 2, ly + 190, th.focusBorder, true, true, a);

        std::string bgMode = std::string("Play in Games: ") + (cfg.bgmInGames ? "ON" : "OFF");
        GlassCache::drawGlass(r, lx + 18, ly + 220, lw - 36, 36, 14, false, th, a);
        drawText(r, fontSm, bgMode, lx + lw / 2, ly + 238, th.textPrimary, true, true, a);
        drawText(r, fontSm, "Y: Toggle   A: Play/Pause", lx + lw / 2, ly + 278, th.textMuted, true, true, a);

        // Right: Track List (Put MP3/OGG in EASYROMS/madora/music)
        int rx = 284, ry = 106 + offsetY, rw = 324, rh = 310;
        GlassCache::drawGlass(r, rx, ry, rw, rh, 24, false, th, a);
        bool isDark = (th.bgTop.r < 128);
        SDL_Color selTint = isDark ? SDL_Color{56, 78, 112, 248} : SDL_Color{226, 242, 255, 248};

        for (int i = 0; i < (int)audio.tracks.size() && i < 5; ++i) {
            int iy = ry + 16 + i * 54;
            bool sel = (i == selectedTrack);
            if (sel) GlassCache::drawGlass(r, rx + 12, iy, rw - 24, 46, 14, true, th, a, selTint);
            drawText(r, fontSm, audio.tracks[i].title, rx + 26, iy + 14, th.textPrimary, false, false, a);
            if (i == audio.currentTrackIdx) {
                drawTextRight(r, fontSm, audio.isPaused ? "||" : ">>", rx + rw - 24, iy + 14, th.focusBorder, a);
            }
        }
        drawText(r, fontSm, "Add MP3/OGG to EASYROMS/madora/music", 320, 442 + offsetY, th.textMuted, true, true, a);
    }
};

} // namespace madora
