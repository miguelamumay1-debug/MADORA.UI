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
#include <filesystem>
#include <algorithm>
#include <functional>
#include <cctype>

namespace madora {

class MusicPlayerView {
public:
    PopupTransition anim;
    int selectedTrack = 0;
    int tab = 0; // 0 música, 1 imágenes, 2 vídeos
    int selectedMedia = 0;
    std::vector<std::pair<std::string, std::string>> images;
    std::vector<std::pair<std::string, std::string>> videos;
    bool imagePreviewOpen = false;
    std::function<void(const std::string&)> onLaunchVideo;

    void open(const AudioManager& audio, const std::string& romsRoot = "/roms") {
        selectedTrack = audio.currentTrackIdx;
        tab = 0;
        selectedMedia = 0;
        imagePreviewOpen = false;
        images.clear(); videos.clear();
        const std::vector<std::string> roots = {romsRoot + "/madora/media", romsRoot + "/madora/images", romsRoot + "/madora/videos", romsRoot + "/madora"};
        const std::vector<std::string> imageExts = {".png", ".jpg", ".jpeg", ".bmp", ".webp"};
        const std::vector<std::string> videoExts = {".mp4", ".mkv", ".avi", ".mov", ".webm"};
        for (const auto& root : roots) {
            std::error_code ec;
            if (!std::filesystem::is_directory(root, ec)) continue;
            for (std::filesystem::directory_iterator it(root, std::filesystem::directory_options::skip_permission_denied, ec), end; it != end; it.increment(ec)) {
                if (ec) { ec.clear(); continue; }
                if (!it->is_regular_file(ec)) continue;
                std::string ext = it->path().extension().string();
                std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                const auto item = std::make_pair(it->path().stem().string(), it->path().string());
                if (std::find(imageExts.begin(), imageExts.end(), ext) != imageExts.end() && std::none_of(images.begin(), images.end(), [&](const auto& x) { return x.second == item.second; })) images.push_back(item);
                if (std::find(videoExts.begin(), videoExts.end(), ext) != videoExts.end() && std::none_of(videos.begin(), videos.end(), [&](const auto& x) { return x.second == item.second; })) videos.push_back(item);
            }
        }
        std::sort(images.begin(), images.end());
        std::sort(videos.begin(), videos.end());
        anim.open();
    }

    bool handleAction(NavAction act, AudioManager& audio, MadoraConfig& cfg, std::function<void()> onSave) {
        if (!anim.active || anim.closing) return false;
        int n = static_cast<int>(audio.tracks.size());
        if (act == NavAction::L1 || act == NavAction::R1) {
            tab = (tab + (act == NavAction::R1 ? 1 : 2)) % 3;
            selectedMedia = 0; imagePreviewOpen = false; audio.play("move"); return true;
        }
        if (tab == 1 && imagePreviewOpen && act == NavAction::B) { imagePreviewOpen = false; audio.play("back"); return true; }
        if (tab != 0) {
            const int count = tab == 1 ? std::min(8, static_cast<int>(images.size())) : std::min(5, static_cast<int>(videos.size()));
            switch (act) {
                case NavAction::Up: if (count) selectedMedia = (selectedMedia - 1 + count) % count; audio.play("move"); return true;
                case NavAction::Down: if (count) selectedMedia = (selectedMedia + 1) % count; audio.play("move"); return true;
                case NavAction::A:
                    if (count) {
                        if (tab == 1) imagePreviewOpen = !imagePreviewOpen;
                        else if (onLaunchVideo) onLaunchVideo(videos[selectedMedia].second);
                        audio.play("select");
                    }
                    return true;
                case NavAction::B: audio.play("back"); anim.close(); return false;
                default: return true;
            }
        }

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
        int offsetY = static_cast<int>(anim.lift());

        MadoraDesignEngine::drawBackground(r, th);
        drawText(r, fontLg, "Multimedia", 32, 58 + offsetY, th.textPrimary, false, false, a);
        const char* tabs[] = {"Música", "Imágenes", "Vídeos"};
        for (int i = 0; i < 3; ++i) {
            const int x = 292 + i * 104;
            if (tab == i) MadoraDesignEngine::drawPanel(r, x, 62 + offsetY, 96, 34, 17, true, th, a);
            drawText(r, fontSm, tabs[i], x + 48, 79 + offsetY, tab == i ? th.textPrimary : th.textMuted, true, true, a);
        }

        if (tab == 1) {
            MadoraDesignEngine::drawPanel(r, 32, 106 + offsetY, 576, 310, 24, true, th, a);
            if (imagePreviewOpen && selectedMedia < static_cast<int>(images.size())) {
                SDL_Texture* image = texCache.get(r, images[selectedMedia].second);
                if (image) {
                    int iw = 0, ih = 0; SDL_QueryTexture(image, nullptr, nullptr, &iw, &ih);
                    float scale = std::min(520.0f / std::max(1, iw), 250.0f / std::max(1, ih));
                    SDL_Rect dst{320 - static_cast<int>(iw * scale) / 2, 244 - static_cast<int>(ih * scale) / 2, static_cast<int>(iw * scale), static_cast<int>(ih * scale)};
                    SDL_RenderCopy(r, image, nullptr, &dst);
                }
                drawText(r, fontSm, images[selectedMedia].first, 320, 390, th.textPrimary, true, true, a);
            } else if (images.empty()) drawText(r, fontMd, "Añade fotos a EASYROMS/madora/media", 320, 260, th.textMuted, true, true, a);
            else for (int i = 0; i < static_cast<int>(images.size()) && i < 8; ++i) {
                const int x = 48 + (i % 4) * 140, y = 126 + (i / 4) * 134;
                if (i == selectedMedia) MadoraDesignEngine::drawPanel(r, x - 4, y - 4, 122, 116, 18, true, th, a);
                SDL_Texture* image = texCache.getRounded(r, images[i].second, 0.08f);
                if (image) { SDL_Rect dst{x, y, 114, 84}; SDL_RenderCopy(r, image, nullptr, &dst); }
                drawTextWrapped(r, fontSm, images[i].first, x, y + 88, 114, 1, th.textPrimary, a);
            }
            drawText(r, fontSm, "↑ / ↓ seleccionar   ·   A ver   ·   L1 / R1 sección   ·   B volver", 320, 442, th.textMuted, true, true, a);
            return;
        }
        if (tab == 2) {
            MadoraDesignEngine::drawPanel(r, 32, 106 + offsetY, 576, 310, 24, false, th, a);
            drawText(r, fontMd, videos.empty() ? "No se encontraron vídeos" : "Biblioteca de vídeos", 56, 128 + offsetY, th.textPrimary, false, false, a);
            if (videos.empty()) drawText(r, fontSm, "Añade archivos MP4, MKV, AVI, MOV o WebM a EASYROMS/madora/media", 56, 172 + offsetY, th.textMuted, false, false, a);
            for (int i = 0; i < static_cast<int>(videos.size()) && i < 5; ++i) {
                const int y = 174 + offsetY + i * 44;
                if (i == selectedMedia) MadoraDesignEngine::drawPanel(r, 48, y, 544, 38, 12, true, th, a);
                drawText(r, fontSm, videos[i].first, 64, y + 10, th.textPrimary, false, false, a);
                drawTextRight(r, fontSm, "▶", 572, y + 10, th.focusBorder, a);
            }
            drawText(r, fontSm, "A: reproducir con el reproductor disponible   ·   B: volver", 320, 442, th.textMuted, true, true, a);
            return;
        }

        // Left: now-playing panel
        int lx = 32, ly = 106 + offsetY, lw = 236, lh = 310;
        MadoraDesignEngine::drawPanel(r, lx, ly, lw, lh, 24, true, th, a);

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
        MadoraDesignEngine::drawPanel(r, lx + 18, ly + 220, lw - 36, 36, 14, false, th, a);
        drawText(r, fontSm, bgMode, lx + lw / 2, ly + 238, th.textPrimary, true, true, a);
        drawText(r, fontSm, "Y: Toggle   A: Play/Pause", lx + lw / 2, ly + 278, th.textMuted, true, true, a);

        // Right: Track List (Put MP3/OGG in EASYROMS/madora/music)
        int rx = 284, ry = 106 + offsetY, rw = 324, rh = 310;
        MadoraDesignEngine::drawPanel(r, rx, ry, rw, rh, 24, false, th, a);
        bool isDark = (th.bgTop.r < 128);
        SDL_Color selTint = isDark ? SDL_Color{56, 78, 112, 248} : SDL_Color{226, 242, 255, 248};

        for (int i = 0; i < (int)audio.tracks.size() && i < 5; ++i) {
            int iy = ry + 16 + i * 54;
            bool sel = (i == selectedTrack);
            if (sel) MadoraDesignEngine::drawPanel(r, rx + 12, iy, rw - 24, 46, 14, true, th, a, selTint);
            drawText(r, fontSm, audio.tracks[i].title, rx + 26, iy + 14, th.textPrimary, false, false, a);
            if (i == audio.currentTrackIdx) {
                drawTextRight(r, fontSm, audio.isPaused ? "||" : ">>", rx + rw - 24, iy + 14, th.focusBorder, a);
            }
        }
        drawText(r, fontSm, "L1 / R1: cambiar sección   ·   AUDIO: EASYROMS/madora/music", 320, 442 + offsetY, th.textMuted, true, true, a);
    }
};

} // namespace madora
