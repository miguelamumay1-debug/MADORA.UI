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
#include <algorithm>
#include <functional>

namespace madora {

class StoreView {
public:
    PopupTransition anim;
    std::vector<StoreEntry> entries;
    int tabIdx = 1; // 0=apps, 1=games (PortMaster), 2=search (matching 12.png)
    int selected = 0;
    std::string searchQuery;
    std::string statusMsg = "PortMaster Catalog  ·  A: Install  ·  L1/R1: Tab  ·  B: Back";
    std::function<void()> onPortInstalled;
    std::function<void()> onOpenSearch;

    void loadCatalog(const std::string& assetsRoot) {
        entries = {
            {"celeste", "Celeste", "PortMaster", "1.4.0", "Precision platformer", "", assetsRoot + "/icons/glyph_ports.png", "games", false},
            {"stardew", "Stardew Valley", "PortMaster", "1.6", "Farming & life RPG", "", assetsRoot + "/icons/glyph_ports.png", "games", false},
            {"am2r", "AM2R", "PortMaster", "1.5.5", "Metroid 2 Remake", "", assetsRoot + "/icons/glyph_ports.png", "games", false},
            {"sm64", "Super Mario 64", "PortMaster", "Render96", "60 FPS native port", "", assetsRoot + "/icons/glyph_ports.png", "games", false},
            {"tmnt", "TMNT: Shredder", "PortMaster", "1.0", "Arcade beat-em-up", "", assetsRoot + "/icons/glyph_ports.png", "games", false},
            {"balatro", "Balatro", "PortMaster", "1.0", "Poker roguelike port", "", assetsRoot + "/icons/glyph_ports.png", "games", false},
            {"moonlight", "Moonlight", "Streaming", "4.3", "60 FPS PC Stream", "", assetsRoot + "/icons/glyph_apps.png", "apps", false},
            {"portmaster_app", "PortMaster", "Utility", "Latest", "Ports Manager", "", assetsRoot + "/icons/glyph_store.png", "apps", false},
            {"aroa", "ArOa Music", "PortMaster", "1.2", "Handheld music player", "", assetsRoot + "/icons/glyph_music.png", "apps", false}
        };
    }

    std::vector<StoreEntry*> filtered() {
        std::vector<StoreEntry*> out;
        for (auto& e : entries) {
            if (tabIdx == 0 && e.category != "apps") continue;
            if (tabIdx == 1 && e.category != "games") continue;
            if (tabIdx == 2 && !searchQuery.empty()) {
                std::string lowN = e.name, lowQ = searchQuery;
                std::transform(lowN.begin(), lowN.end(), lowN.begin(), ::tolower);
                std::transform(lowQ.begin(), lowQ.end(), lowQ.begin(), ::tolower);
                if (lowN.find(lowQ) == std::string::npos) continue;
            }
            out.push_back(&e);
        }
        return out;
    }

    bool handleAction(NavAction act, AudioManager& audio, const std::string& portsDir) {
        if (!anim.active || anim.closing) return false;
        auto list = filtered();
        int n = static_cast<int>(list.size());

        switch (act) {
            case NavAction::L1:
                tabIdx = (tabIdx + 2) % 3;
                selected = 0;
                audio.play("move");
                return true;
            case NavAction::R1:
                tabIdx = (tabIdx + 1) % 3;
                selected = 0;
                audio.play("move");
                return true;
            case NavAction::SearchCombo:
            case NavAction::Y:
                tabIdx = 2;
                audio.play("select");
                if (onOpenSearch) onOpenSearch();
                return true;
            case NavAction::Left:
                if (n > 0) selected = (selected - 1 + n) % n;
                audio.play("move");
                return true;
            case NavAction::Right:
                if (n > 0) selected = (selected + 1) % n;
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
                if (n > 0 && selected < n) {
                    audio.play("open");
                    list[selected]->installed = !list[selected]->installed;
                    statusMsg = (list[selected]->installed ? "Installed " : "Removed ") + list[selected]->name + " (" + portsDir + ")";
                    if (onPortInstalled) onPortInstalled();
                }
                return true;
            case NavAction::B:
                audio.play("back");
                anim.close();
                return false;
            default: break;
        }
        return true;
    }

    // 12.png layout: circular 'm' top-left + apps | games | search + 3x2 grid
    void render(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm,
                const ThemeColors& th, const std::string& activeUser) {
        if (!anim.active) return;
        float a = anim.alpha();
        float s = anim.scale();
        int offsetY = static_cast<int>((1.0f - s) * 80.0f);

        GlassCache::drawBackdrop(r, th);

        // Top-left circular user avatar ('m')
        GlassCache::drawGlass(r, 24, 24 + offsetY, 48, 48, 24, false, th, a);
        std::string init = activeUser.empty() ? "m" : activeUser.substr(0, 1);
        drawText(r, fontLg, init, 48, 48 + offsetY, th.textPrimary, true, true, a);

        // Center tabs: apps | games | search (matching 12.png)
        const char* tabs[] = {"apps", "games", "search"};
        int widths[] = {92, 114, 96};
        int tx = 178;
        for (int t = 0; t < 3; ++t) {
            bool active = (tabIdx == t);
            if (active) GlassCache::drawGlass(r, tx, 30 + offsetY, widths[t], 36, 18, false, th, a);
            drawText(r, fontMd, tabs[t], tx + widths[t] / 2, 48 + offsetY,
                     active ? th.textPrimary : th.textMuted, true, true, a);
            tx += widths[t] + 10;
        }

        auto list = filtered();
        int startX = 64, startY = 104 + offsetY, cardW = 156, cardH = 148, gap = 22;
        for (int i = 0; i < (int)list.size() && i < 6; ++i) {
            int col = i % 3;
            int row = i / 3;
            int cx = startX + col * (cardW + gap);
            int cy = startY + row * (cardH + gap);
            bool sel = (i == selected);

            GlassCache::drawGlass(r, cx, cy, cardW, cardH, 24, sel, th, a);

            SDL_Texture* tex = texCache.get(r, list[i]->iconPath);
            if (tex) {
                SDL_SetTextureAlphaMod(tex, static_cast<Uint8>(255 * a));
                SDL_Rect dst{cx + (cardW - 64) / 2, cy + 16, 64, 64};
                SDL_RenderCopy(r, tex, nullptr, &dst);
            }
            drawText(r, fontSm, list[i]->name, cx + cardW / 2, cy + 98, th.textPrimary, true, true, a);
            std::string badge = list[i]->installed ? "Installed" : list[i]->author;
            drawText(r, fontSm, badge, cx + cardW / 2, cy + 124, sel ? th.focusBorder : th.textMuted, true, true, a);
        }

        drawText(r, fontSm, statusMsg, 320, 444 + offsetY, th.textMuted, true, true, a);
    }
};

} // namespace madora
