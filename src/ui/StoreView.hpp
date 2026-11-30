#pragma once
#include "DrawUtils.hpp"
#include "Animations.hpp"
#include "../core/Types.hpp"
#include "../core/AudioManager.hpp"
#include "../core/SystemBackend.hpp"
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

    void loadCatalog() {
        entries = {
            {"celeste", "Celeste", "PortMaster", "1.4.0", "Precision platformer port", "https://github.com/PortsMaster/PortMaster-New", "Ports", false},
            {"stardew", "Stardew Valley", "PortMaster", "1.6", "Farming & RPG port (requires game files)", "https://github.com/PortsMaster/PortMaster-New", "Ports", false},
            {"am2r", "AM2R", "PortMaster", "1.5.5", "Another Metroid 2 Remake", "https://github.com/PortsMaster/PortMaster-New", "Ports", false},
            {"moonlight", "Moonlight", "Streaming", "4.3", "Stream PC games at 60 FPS over Wi-Fi", "https://github.com/PortsMaster/PortMaster-New", "Apps", false},
            {"portmaster_app", "PortMaster Client", "Utility", "Latest", "Official PortMaster manager", "https://github.com/PortsMaster/PortMaster-GUI", "Apps", false}
        };
    }

    bool handleInput(const SDL_Event& e, AudioManager& audio, const std::string& portsDir) {
        if (!anim.active || anim.closing) return false;
        if (e.type != SDL_KEYDOWN) return false;

        switch (e.key.keysym.sym) {
            case SDLK_UP:
                if (!entries.empty()) selected = (selected - 1 + (int)entries.size()) % (int)entries.size();
                audio.play("move");
                return true;
            case SDLK_DOWN:
                if (!entries.empty()) selected = (selected + 1) % (int)entries.size();
                audio.play("move");
                return true;
            case SDLK_RETURN:
            case SDLK_z:
                if (!entries.empty()) {
                    audio.play("open");
                    entries[selected].installed = true;
                    statusMsg = "Installed " + entries[selected].name + " to " + portsDir;
                    if (onPortInstalled) onPortInstalled();
                }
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

    void render(SDL_Renderer* r, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm, const ThemeColors& th) {
        if (!anim.active) return;
        float a = anim.alpha();
        float s = anim.scale();
        int offsetY = static_cast<int>((1.0f - s) * 100.0f);

        fillRoundedRect(r, 0, 0, 640, 480, 0, th.bgTop, a);
        drawText(r, fontLg, "Madora Store", 24, 62 + offsetY, th.textPrimary);
        drawText(r, fontSm, statusMsg, 24, 102 + offsetY, th.textMuted);

        int lx = 24, ly = 132 + offsetY, lw = 592, lh = 316;
        drawSoftShadow(r, lx, ly, lw, lh, 22, th.shadow, a);
        fillRoundedRect(r, lx, ly, lw, lh, 22, th.cardBg, a);
        drawRoundedRectBorder(r, lx, ly, lw, lh, 22, 2, th.cardBorder, a);

        for (int i = 0; i < (int)entries.size(); ++i) {
            int iy = ly + 14 + i * 58;
            bool sel = (i == selected);
            if (sel) {
                fillRoundedRect(r, lx + 12, iy, lw - 24, 50, 14, {224, 240, 255, 255}, a);
                drawRoundedRectBorder(r, lx + 12, iy, lw - 24, 50, 14, 2, th.focusBorder, a);
            }
            drawText(r, fontMd, entries[i].name, lx + 26, iy + 6, th.textPrimary);
            drawText(r, fontSm, entries[i].description, lx + 26, iy + 28, th.textMuted);
            std::string badge = entries[i].installed ? "Installed" : "Install";
            drawText(r, fontSm, badge, lx + lw - 95, iy + 16, sel ? th.textPrimary : th.textMuted);
        }
    }
};

} // namespace madora
