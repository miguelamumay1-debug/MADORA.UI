#pragma once
#include "DrawUtils.hpp"
#include "Animations.hpp"
#include "TextureCache.hpp"
#include "../core/Types.hpp"
#include "../core/AudioManager.hpp"
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <vector>
#include <string>
#include <functional>

namespace madora {

class StoreView {
public:
    PopupTransition anim;
    std::vector<StoreEntry> entries;
    int selected = 0;
    std::string statusMsg = "Press A to install Port / App";
    std::function<void()> onPortInstalled;

    void loadCatalog(const std::string& assetsRoot) {
        entries = {
            {"celeste", "Celeste", "PortMaster", "1.4.0", "Platformer port", "", assetsRoot + "/icons/icon_ports.png", "Games", false},
            {"stardew", "Stardew Valley", "PortMaster", "1.6", "Farming RPG", "", assetsRoot + "/icons/icon_ports.png", "Games", false},
            {"am2r", "AM2R", "PortMaster", "1.5.5", "Metroid 2 Remake", "", assetsRoot + "/icons/icon_ports.png", "Games", false},
            {"moonlight", "Moonlight", "Streaming", "4.3", "60 FPS PC Stream", "", assetsRoot + "/icons/icon_apps.png", "Apps", false},
            {"portmaster_app", "PortMaster", "Utility", "Latest", "Ports Manager", "", assetsRoot + "/icons/icon_store.png", "Apps", false},
            {"retroarch", "RetroArch", "Emulators", "1.19", "Multi-system cores", "", assetsRoot + "/icons/icon_emulators.png", "Emulators", false}
        };
    }

    bool handleInput(const SDL_Event& e, AudioManager& audio, const std::string& portsDir) {
        if (!anim.active || anim.closing) return false;
        if (e.type != SDL_KEYDOWN) return false;
        int n = static_cast<int>(entries.size());
        if (n == 0) return true;

        switch (e.key.keysym.sym) {
            case SDLK_LEFT:
                selected = (selected - 1 + n) % n;
                audio.play("move");
                return true;
            case SDLK_RIGHT:
                selected = (selected + 1) % n;
                audio.play("move");
                return true;
            case SDLK_UP:
                if (selected - 3 >= 0) selected -= 3;
                audio.play("move");
                return true;
            case SDLK_DOWN:
                if (selected + 3 < n) selected += 3;
                audio.play("move");
                return true;
            case SDLK_RETURN:
            case SDLK_z:
                audio.play("open");
                entries[selected].installed = true;
                statusMsg = "Installed " + entries[selected].name + " to " + portsDir;
                if (onPortInstalled) onPortInstalled();
                return true;
            case SDLK_ESCAPE:
            case SDLK_x:
                audio.play("back");
                anim.close();
                return false;
            default: break;
        }
        return true;
    }

    void render(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm, const ThemeColors& th) {
        if (!anim.active) return;
        float a = anim.alpha();
        float s = anim.scale();
        int offsetY = static_cast<int>((1.0f - s) * 90.0f);

        fillRoundedRect(r, 0, 0, 640, 480, 0, th.bgTop, a);
        drawText(r, fontLg, "Madora Store", 24, 58 + offsetY, th.textPrimary);
        drawText(r, fontSm, statusMsg, 24, 94 + offsetY, th.textMuted);

        // Android-style 3x2 single-page card grid
        int startX = 28, startY = 126 + offsetY, cardW = 184, cardH = 154, gap = 16;
        for (int i = 0; i < (int)entries.size(); ++i) {
            int col = i % 3;
            int row = i / 3;
            int cx = startX + col * (cardW + gap);
            int cy = startY + row * (cardH + gap);
            bool sel = (i == selected);

            if (sel) drawSoftShadow(r, cx - 2, cy - 2, cardW + 4, cardH + 4, 22, th.focusGlow, a);
            else drawSoftShadow(r, cx, cy, cardW, cardH, 20, th.shadow, a);

            fillRoundedRect(r, cx, cy, cardW, cardH, 20, th.cardBg, a);
            drawRoundedRectBorder(r, cx, cy, cardW, cardH, 20, sel ? 3 : 2,
                                  sel ? th.focusBorder : th.cardBorder, a);

            SDL_Texture* tex = texCache.get(r, entries[i].iconPath);
            if (tex) {
                SDL_Rect dst{cx + (cardW - 76) / 2, cy + 12, 76, 76};
                SDL_RenderCopy(r, tex, nullptr, &dst);
            }
            drawText(r, fontMd, entries[i].name, cx + cardW / 2, cy + 102, th.textPrimary, true, true);
            std::string badge = entries[i].installed ? "Installed" : entries[i].category;
            drawText(r, fontSm, badge, cx + cardW / 2, cy + 130, sel ? th.textPrimary : th.textMuted, true, true);
        }
    }
};

} // namespace madora
