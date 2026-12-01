#pragma once
#include "DrawUtils.hpp"
#include "Animations.hpp"
#include "TextureCache.hpp"
#include "../core/Types.hpp"
#include "../core/AudioManager.hpp"
#include "../core/InputManager.hpp"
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
    std::string statusMsg = "Press A to install Port / App  ·  B to return";
    std::function<void()> onPortInstalled;

    void loadCatalog(const std::string& assetsRoot) {
        entries = {
            {"celeste", "Celeste", "PortMaster", "1.4.0", "Platformer port", "", assetsRoot + "/icons/glyph_ports.png", "Games", false},
            {"stardew", "Stardew Valley", "PortMaster", "1.6", "Farming RPG", "", assetsRoot + "/icons/glyph_ports.png", "Games", false},
            {"am2r", "AM2R", "PortMaster", "1.5.5", "Metroid 2 Remake", "", assetsRoot + "/icons/glyph_ports.png", "Games", false},
            {"moonlight", "Moonlight", "Streaming", "4.3", "60 FPS PC Stream", "", assetsRoot + "/icons/glyph_apps.png", "Apps", false},
            {"portmaster_app", "PortMaster", "Utility", "Latest", "Ports Manager", "", assetsRoot + "/icons/glyph_store.png", "Apps", false},
            {"retroarch", "RetroArch", "Emulators", "1.19", "Multi-system cores", "", assetsRoot + "/icons/glyph_emulators.png", "Emulators", false}
        };
    }

    bool handleAction(NavAction act, AudioManager& audio, const std::string& portsDir) {
        if (!anim.active || anim.closing) return false;
        int n = static_cast<int>(entries.size());
        if (n == 0) return true;

        switch (act) {
            case NavAction::Left:
                selected = (selected - 1 + n) % n;
                audio.play("move");
                return true;
            case NavAction::Right:
                selected = (selected + 1) % n;
                audio.play("move");
                return true;
            case NavAction::Up:
                if (selected - 3 >= 0) selected -= 3;
                audio.play("move");
                return true;
            case NavAction::Down:
                if (selected + 3 < n) selected += 3;
                audio.play("move");
                return true;
            case NavAction::A:
                audio.play("open");
                entries[selected].installed = true;
                statusMsg = "Installed " + entries[selected].name + " to " + portsDir;
                if (onPortInstalled) onPortInstalled();
                return true;
            case NavAction::B:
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
        int offsetY = static_cast<int>((1.0f - s) * 80.0f);

        fillRoundedRect(r, 0, 0, 640, 480, 0, th.tintOverlay, 0.45f * a);
        GlassCache::drawBackdrop(r, th);
        drawText(r, fontLg, "Madora Store", 24, 58 + offsetY, th.textPrimary, false, false, a);
        drawText(r, fontSm, statusMsg, 24, 94 + offsetY, th.textMuted, false, false, a);

        int startX = 28, startY = 128 + offsetY, cardW = 184, cardH = 152, gap = 16;
        for (int i = 0; i < (int)entries.size(); ++i) {
            int col = i % 3;
            int row = i / 3;
            int cx = startX + col * (cardW + gap);
            int cy = startY + row * (cardH + gap);
            bool sel = (i == selected);

            GlassCache::drawGlass(r, cx, cy, cardW, cardH, 22, sel, th, a);

            SDL_Texture* tex = texCache.get(r, entries[i].iconPath);
            if (tex) {
                SDL_SetTextureAlphaMod(tex, static_cast<Uint8>(255 * a));
                SDL_Rect dst{cx + (cardW - 68) / 2, cy + 16, 68, 68};
                SDL_RenderCopy(r, tex, nullptr, &dst);
            }
            drawText(r, fontMd, entries[i].name, cx + cardW / 2, cy + 104, th.textPrimary, true, true, a);
            std::string badge = entries[i].installed ? "Installed" : entries[i].category;
            drawText(r, fontSm, badge, cx + cardW / 2, cy + 130, sel ? th.focusBorder : th.textMuted, true, true, a);
        }
    }
};

} // namespace madora
