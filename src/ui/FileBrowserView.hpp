#pragma once
#include "DrawUtils.hpp"
#include "Animations.hpp"
#include "TextureCache.hpp"
#include "../core/AudioManager.hpp"
#include "../core/InputManager.hpp"
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <filesystem>
#include <vector>
#include <string>
#include <algorithm>
#include <functional>

namespace fs = std::filesystem;

namespace madora {

struct FileEntry {
    std::string name;
    std::string fullPath;
    bool isDir = false;
    uintmax_t sizeBytes = 0;
};

class FileBrowserView {
public:
    enum class SelectMode { Wallpaper, Avatar, AppIcon, AppBackground, LockScreenWallpaper, Gallery };
    PopupTransition anim;
    std::string rootDir = "/roms";
    std::string currentDir = "/roms";
    std::vector<FileEntry> entries;
    int selected = 0;
    bool galleryPreviewOpen = false;
    SelectMode selectMode = SelectMode::Wallpaper;
    std::string statusHint = "A: Open   Y: Set Image as Wallpaper   B: Back";

    std::function<void(const std::string& shPath)> onRunScript;
    std::function<void(const std::string& imgPath)> onSetWallpaper;
    std::function<void(const std::string& imgPath)> onSetAvatar;
    std::function<void(const std::string& imgPath)> onSetIcon;
    std::function<void(const std::string& imgPath)> onSetAppBackground;
    std::function<void(const std::string& imgPath)> onSetLockScreenWallpaper;

    void open(const std::string& startDir) {
        selectMode = SelectMode::Wallpaper;
        galleryPreviewOpen = false;
        statusHint = "A: Abrir   ·   Y: Usar como fondo   ·   B: Volver";
        rootDir = fs::exists(startDir) ? startDir : ".";
        currentDir = rootDir;
        loadDir();
        anim.open();
    }

    void openAvatar(const std::string& startDir) {
        open(startDir);
        selectMode = SelectMode::Avatar;
        statusHint = "A: Abrir   ·   Y: Usar como foto de perfil   ·   B: Volver";
    }

    void openAppIcon(const std::string& startDir) {
        open(startDir);
        selectMode = SelectMode::AppIcon;
        statusHint = "A: Abrir   ·   Y: Usar como icono   ·   B: Volver";
    }

    void openAppBackground(const std::string& startDir) {
        open(startDir);
        selectMode = SelectMode::AppBackground;
        statusHint = "A: Abrir   ·   Y: Usar como carátula/fondo   ·   B: Volver";
    }

    void openLockScreenWallpaper(const std::string& startDir) {
        open(startDir);
        selectMode = SelectMode::LockScreenWallpaper;
        statusHint = "A: Abrir   ·   Y: Usar como fondo de bloqueo   ·   B: Volver";
    }

    void openGallery(const std::string& startDir) {
        open(startDir);
        selectMode = SelectMode::Gallery;
        galleryPreviewOpen = false;
        statusHint = "A: Ver captura   ·   B: Volver";
    }

    void loadDir() {
        entries.clear();
        selected = 0;
        if (!fs::exists(currentDir) || !fs::is_directory(currentDir)) return;

        for (const auto& e : fs::directory_iterator(currentDir, fs::directory_options::skip_permission_denied)) {
            FileEntry fe;
            fe.name = e.path().filename().string();
            fe.fullPath = e.path().string();
            fe.isDir = e.is_directory();
            if (!fe.isDir) {
                std::error_code ec;
                fe.sizeBytes = e.file_size(ec);
            }
            entries.push_back(fe);
        }
        std::sort(entries.begin(), entries.end(), [](const FileEntry& a, const FileEntry& b) {
            if (a.isDir != b.isDir) return a.isDir > b.isDir;
            return a.name < b.name;
        });
    }

    bool handleAction(NavAction act, AudioManager& audio) {
        if (!anim.active || anim.closing) return false;
        int n = static_cast<int>(entries.size());

        switch (act) {
            case NavAction::Up:
                if (n > 0) selected = (selected - 1 + n) % n;
                audio.play("move");
                return true;
            case NavAction::Down:
                if (n > 0) selected = (selected + 1) % n;
                audio.play("move");
                return true;
            case NavAction::A:
                if (n > 0 && selected < n) {
                    const auto& item = entries[selected];
                    if (item.isDir) {
                        currentDir = item.fullPath;
                        loadDir();
                        audio.play("select");
                    } else if (fs::path(item.fullPath).extension() == ".sh") {
                        audio.play("open");
                        if (onRunScript) onRunScript(item.fullPath);
                    } else if (selectMode == SelectMode::Gallery) {
                        galleryPreviewOpen = true;
                        audio.play("select");
                    } else {
                        audio.play("move");
                    }
                }
                return true;
            case NavAction::Y:
                if (selectMode == SelectMode::Gallery) {
                    audio.play("move");
                    return true;
                }
                if (n > 0 && selected < n && !entries[selected].isDir) {
                    std::string ext = fs::path(entries[selected].fullPath).extension().string();
                    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
                    if (ext == ".png" || ext == ".jpg" || ext == ".jpeg") {
                        audio.play("select");
                        if (selectMode == SelectMode::Avatar) {
                            if (onSetAvatar) onSetAvatar(entries[selected].fullPath);
                        } else if (selectMode == SelectMode::AppIcon) {
                            if (onSetIcon) onSetIcon(entries[selected].fullPath);
                        } else if (selectMode == SelectMode::AppBackground) {
                            if (onSetAppBackground) onSetAppBackground(entries[selected].fullPath);
                        } else if (selectMode == SelectMode::LockScreenWallpaper) {
                            if (onSetLockScreenWallpaper) onSetLockScreenWallpaper(entries[selected].fullPath);
                        } else if (onSetWallpaper) onSetWallpaper(entries[selected].fullPath);
                    } else {
                        audio.play("error");
                    }
                }
                return true;
            case NavAction::B: {
                audio.play("back");
                if (galleryPreviewOpen) {
                    galleryPreviewOpen = false;
                } else if (currentDir != rootDir) {
                    currentDir = fs::path(currentDir).parent_path().string();
                    if (currentDir.empty()) currentDir = rootDir;
                    loadDir();
                } else {
                    anim.close();
                    return false;
                }
                return true;
            }
            default: break;
        }
        return true;
    }

    void render(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm, const ThemeColors& th) {
        if (!anim.active) return;
        float a = anim.alpha();
        int offsetY = static_cast<int>(anim.lift());

        MadoraDesignEngine::drawBackground(r, th);
        drawText(r, fontLg, selectMode == SelectMode::Gallery ? "Álbum de capturas" : "Archivos", 32, 58 + offsetY, th.textPrimary, false, false, a);
        drawTextRight(r, fontSm, currentDir, 608, 68 + offsetY, th.textMuted, a);

        int lx = 32, ly = 104 + offsetY, lw = selectMode == SelectMode::Gallery ? 220 : 576, lh = 318;
        MadoraDesignEngine::drawPanel(r, lx, ly, lw, lh, 22, false, th, a);

        bool isDark = (th.bgTop.r < 128);
        SDL_Color selTint = isDark ? SDL_Color{56, 78, 112, 248} : SDL_Color{226, 242, 255, 248};

        if (entries.empty()) {
            drawText(r, fontMd, "Folder is empty", lx + lw / 2, ly + lh / 2, th.textMuted, true, true, a);
        } else {
            int start = std::max(0, selected - 5);
            for (int i = start; i < (int)entries.size() && i < start + 6; ++i) {
                int row = i - start;
                int iy = ly + 12 + row * 48;
                bool sel = (i == selected);
                if (sel) MadoraDesignEngine::drawPanel(r, lx + 12, iy, lw - 24, 42, 12, true, th, a, selTint);

                std::string label = (entries[i].isDir ? "[DIR] " : "") + entries[i].name;
                if (label.size() > 42) label = label.substr(0, 41) + "...";
                drawText(r, fontSm, label, lx + 24, iy + 13, th.textPrimary, false, false, a);

                if (!entries[i].isDir) {
                    std::string sz = entries[i].sizeBytes >= 1048576
                        ? std::to_string(entries[i].sizeBytes / 1048576) + " MB"
                        : std::to_string(std::max<uintmax_t>(1, entries[i].sizeBytes / 1024)) + " KB";
                    drawTextRight(r, fontSm, sz, lx + lw - 24, iy + 13, th.textMuted, a);
                }
            }
        }

        if (selectMode == SelectMode::Gallery) {
            const int px = 270, py = 104 + offsetY, pw = 338, ph = 318;
            MadoraDesignEngine::drawPanel(r, px, py, pw, ph, 22, galleryPreviewOpen, th, a);
            const FileEntry* selectedImage = selected >= 0 && selected < static_cast<int>(entries.size()) && !entries[selected].isDir
                ? &entries[selected] : nullptr;
            SDL_Texture* preview = (selectedImage && galleryPreviewOpen)
                ? texCache.get(r, selectedImage->fullPath) : nullptr;
            if (preview) {
                SDL_Rect dst{px + 12, py + 12, pw - 24, ph - 48};
                int sw = 0, sh = 0; SDL_QueryTexture(preview, nullptr, nullptr, &sw, &sh);
                if (sw > 0 && sh > 0) {
                    const float s = std::min(dst.w / static_cast<float>(sw), dst.h / static_cast<float>(sh));
                    const int w = static_cast<int>(sw * s), h = static_cast<int>(sh * s);
                    dst.x += (dst.w - w) / 2; dst.y += (dst.h - h) / 2; dst.w = w; dst.h = h;
                    SDL_RenderCopy(r, preview, nullptr, &dst);
                }
            } else {
                drawText(r, fontMd, "Selecciona una captura", px + pw / 2, py + ph / 2,
                         th.textMuted, true, true, a);
            }
            if (selectedImage) drawText(r, fontSm, selectedImage->name, px + pw / 2, py + ph - 18,
                                         th.textPrimary, true, true, a);
        }

        drawText(r, fontSm, statusHint, 320, 444 + offsetY, th.textMuted, true, true, a);
    }
};

} // namespace madora
