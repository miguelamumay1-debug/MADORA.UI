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

namespace madora {

class HomeView {
public:
    HomeFilter filter = HomeFilter::All;
    int selectedIdx = 0;
    int dockIdx = -1; // -1 = grid focused, 0..4 = dock icons, 5 = Edit home
    bool editMode = false;
    int grabIdx = -1;

    AnimValue cardScales[32];

    void initAnims() {
        for (auto& a : cardScales) {
            a.snap(1.0f);
            a.speed = 16.0f;
        }
    }

    std::vector<AppItem> filteredItems(const std::vector<AppItem>& all) const {
        std::vector<AppItem> out;
        for (const auto& item : all) {
            if (filter == HomeFilter::All) {
                out.push_back(item);
            } else if (filter == HomeFilter::Ports &&
                       (item.kind == ItemKind::PortGame || item.kind == ItemKind::PortsHub)) {
                out.push_back(item);
            } else if (filter == HomeFilter::Apps &&
                       (item.kind == ItemKind::StoreApp || item.kind == ItemKind::SystemApp || item.kind == ItemKind::CustomWidget)) {
                out.push_back(item);
            }
        }
        return out;
    }

    void update(float dt, int itemCount) {
        for (int i = 0; i < 32 && i < itemCount; ++i) {
            cardScales[i].target = (dockIdx == -1 && i == selectedIdx) ? 1.07f : 1.0f;
            cardScales[i].update(dt);
        }
    }

    void renderTopBar(SDL_Renderer* r, TTF_Font* fontLg, TTF_Font* fontSm, const ThemeColors& th,
                      const std::string& clockStr, int batteryPct, bool wifiOn, float alphaMul = 1.0f) {
        // Left: "Madora"
        drawText(r, fontLg, "Madora", 22, 14, th.textPrimary);

        // Right: Floating capsule with Wi-Fi, Clock, Battery (matching 6.png & 7.png)
        int px = 420, py = 12, pw = 200, ph = 38;
        drawSoftShadow(r, px, py, pw, ph, 19, th.shadow, alphaMul);
        fillRoundedRect(r, px, py, pw, ph, 19, th.cardBg, alphaMul);
        drawRoundedRectBorder(r, px, py, pw, ph, 19, 2, th.cardBorder, alphaMul);

        // Wi-Fi indicator dot/arcs
        SDL_Color wifiCol = wifiOn ? SDL_Color{56, 165, 110, 255} : th.textMuted;
        fillRoundedRect(r, px + 18, py + 15, 8, 8, 4, wifiCol, alphaMul);

        // Clock
        drawText(r, fontSm, clockStr, px + 42, py + 10, th.textPrimary);

        // Battery pill + %
        drawRoundedRectBorder(r, px + 114, py + 12, 26, 14, 3, 2, th.textPrimary, alphaMul);
        int fillW = std::max(2, (20 * batteryPct) / 100);
        fillRoundedRect(r, px + 117, py + 15, fillW, 8, 1,
                        batteryPct > 20 ? th.textPrimary : SDL_Color{220, 75, 75, 255}, alphaMul);
        drawText(r, fontSm, std::to_string(batteryPct) + "%", px + 146, py + 10, th.textPrimary);
    }

    void render(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm,
                const ThemeColors& th, const std::vector<AppItem>& allItems, const std::string& assetsRoot) {
        auto items = filteredItems(allItems);

        // Filter pills: All | Ports | Apps (matching 6.png)
        const char* tabs[] = {"All", "Ports", "Apps"};
        int tx = 216;
        for (int t = 0; t < 3; ++t) {
            bool active = (static_cast<int>(filter) == t);
            int tw = 74, thH = 30;
            if (active) {
                drawSoftShadow(r, tx, 56, tw, thH, 15, th.shadow);
                fillRoundedRect(r, tx, 56, tw, thH, 15, th.cardBg);
                drawRoundedRectBorder(r, tx, 56, tw, thH, 15, 2, th.cardBorder);
            }
            drawText(r, fontSm, tabs[t], tx + tw / 2, 56 + thH / 2,
                     active ? th.textPrimary : th.textMuted, true, true);
            tx += tw + 8;
        }

        // Edit home banner if active
        if (editMode) {
            drawText(r, fontSm, "EDIT HOME: Press A to grab/drop card, B to finish", 24, 62, {45, 125, 210, 255});
        }

        // 4x2 Card Grid (matching 6.png)
        int startX = 28, startY = 98, cardSize = 132, gap = 16;
        int col = 0, row = 0;
        for (int i = 0; i < (int)items.size() && row < 2; ++i) {
            int span = std::min(2, items[i].spanX);
            if (col + span > 4) {
                col = 0;
                row++;
                if (row >= 2) break;
            }
            int baseW = cardSize * span + gap * (span - 1);
            int baseH = cardSize;
            int bx = startX + col * (cardSize + gap);
            int by = startY + row * (cardSize + gap);

            float s = (i < 32) ? cardScales[i].current : 1.0f;
            int cw = static_cast<int>(baseW * s);
            int ch = static_cast<int>(baseH * s);
            int cx = bx - (cw - baseW) / 2;
            int cy = by - (ch - baseH) / 2;

            bool focused = (dockIdx == -1 && i == selectedIdx);
            if (focused) {
                drawSoftShadow(r, cx - 2, cy - 2, cw + 4, ch + 4, 24, th.focusGlow);
            } else {
                drawSoftShadow(r, cx, cy, cw, ch, 22, th.shadow);
            }

            fillRoundedRect(r, cx, cy, cw, ch, 22, th.cardBg);
            drawRoundedRectBorder(r, cx, cy, cw, ch, 22, focused ? 3 : 2,
                                  focused ? th.focusBorder : th.cardBorder);

            SDL_Texture* tex = texCache.get(r, items[i].iconPath);
            if (tex) {
                SDL_Rect dst{cx + 10, cy + 10, cw - 20, ch - 20};
                SDL_RenderCopy(r, tex, nullptr, &dst);
            } else {
                drawText(r, fontMd, items[i].title, cx + cw / 2, cy + ch / 2, th.textPrimary, true, true);
            }

            // Selected title pill below or inside bottom
            if (focused) {
                fillRoundedRect(r, cx + 10, cy + ch - 26, cw - 20, 20, 10, {235, 246, 255, 235});
                drawText(r, fontSm, items[i].title, cx + cw / 2, cy + ch - 16, th.textPrimary, true, true);
            }

            col += span;
            if (col >= 4) { col = 0; row++; }
        }

        // Bottom Dock (matching 6.png: centered 5-icon capsule + Edit home pill right)
        int dx = 178, dy = 408, dw = 284, dh = 54;
        drawSoftShadow(r, dx, dy, dw, dh, 27, th.shadow);
        fillRoundedRect(r, dx, dy, dw, dh, 27, th.cardBg);
        drawRoundedRectBorder(r, dx, dy, dw, dh, 27, 2, th.cardBorder);

        const std::string dockIcons[5] = {
            assetsRoot + "/icons/icon_home.png",
            assetsRoot + "/icons/icon_ports.png",
            assetsRoot + "/icons/icon_media.png",
            assetsRoot + "/icons/icon_files.png",
            assetsRoot + "/icons/icon_settings.png"
        };
        for (int d = 0; d < 5; ++d) {
            int ix = dx + 16 + d * 52;
            int iy = dy + 7;
            bool dFocus = (dockIdx == d);
            if (dFocus) {
                fillRoundedRect(r, ix - 3, iy - 3, 44, 44, 14, {218, 238, 255, 255});
                drawRoundedRectBorder(r, ix - 3, iy - 3, 44, 44, 14, 2, th.focusBorder);
            }
            SDL_Texture* itex = texCache.get(r, dockIcons[d]);
            if (itex) {
                SDL_Rect dst{ix, iy, 38, 38};
                SDL_RenderCopy(r, itex, nullptr, &dst);
            }
        }

        // "Edit home" pill on bottom-right
        int ex = 496, ey = 418, ew = 124, eh = 34;
        bool eFocus = (dockIdx == 5 || editMode);
        drawSoftShadow(r, ex, ey, ew, eh, 17, th.shadow);
        fillRoundedRect(r, ex, ey, ew, eh, 17, eFocus ? SDL_Color{224, 240, 255, 255} : th.cardBg);
        drawRoundedRectBorder(r, ex, ey, ew, eh, 17, eFocus ? 2 : 1, eFocus ? th.focusBorder : th.cardBorder);
        drawText(r, fontSm, editMode ? "Done" : "Edit home", ex + ew / 2, ey + eh / 2, th.textPrimary, true, true);
    }
};

} // namespace madora
