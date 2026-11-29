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

    AnimValue scrollY;
    AnimValue cardScales[128];

    void initAnims() {
        scrollY.snap(0.0f);
        scrollY.speed = 14.0f;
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
            } else if (filter == HomeFilter::Games &&
                       (item.kind == ItemKind::PortGame || item.kind == ItemKind::PortsHub)) {
                out.push_back(item);
            } else if (filter == HomeFilter::Emulators &&
                       item.kind == ItemKind::EmulatorSystem) {
                out.push_back(item);
            } else if (filter == HomeFilter::Apps &&
                       (item.kind == ItemKind::StoreApp || item.kind == ItemKind::SystemApp || item.kind == ItemKind::CustomWidget)) {
                out.push_back(item);
            }
        }
        return out;
    }

    void update(float dt, int itemCount) {
        scrollY.update(dt);
        for (int i = 0; i < 128 && i < itemCount; ++i) {
            cardScales[i].target = (dockIdx == -1 && i == selectedIdx) ? 1.06f : 1.0f;
            cardScales[i].update(dt);
        }
    }

    void ensureVisible(int idx, int cols = 4) {
        int row = idx / cols;
        int cellH = 148;
        int targetTop = row * cellH;
        int viewH = 296;
        if (targetTop < static_cast<int>(scrollY.target)) {
            scrollY.target = static_cast<float>(targetTop);
        } else if (targetTop + 132 > static_cast<int>(scrollY.target) + viewH) {
            scrollY.target = static_cast<float>(targetTop + 132 - viewH);
        }
        if (scrollY.target < 0.0f) scrollY.target = 0.0f;
    }

    void renderTopBar(SDL_Renderer* r, TTF_Font* fontLg, TTF_Font* fontSm, const ThemeColors& th,
                      const std::string& clockStr, int batteryPct, bool wifiOn, float alphaMul = 1.0f) {
        drawText(r, fontLg, "Madora", 22, 14, th.textPrimary);

        int px = 420, py = 12, pw = 200, ph = 38;
        drawSoftShadow(r, px, py, pw, ph, 19, th.shadow, alphaMul);
        fillRoundedRect(r, px, py, pw, ph, 19, th.cardBg, alphaMul);
        drawRoundedRectBorder(r, px, py, pw, ph, 19, 2, th.cardBorder, alphaMul);

        SDL_Color wifiCol = wifiOn ? SDL_Color{56, 165, 110, 255} : th.textMuted;
        fillRoundedRect(r, px + 18, py + 15, 8, 8, 4, wifiCol, alphaMul);
        drawText(r, fontSm, clockStr, px + 42, py + 10, th.textPrimary);

        drawRoundedRectBorder(r, px + 114, py + 12, 26, 14, 3, 2, th.textPrimary, alphaMul);
        int fillW = std::max(2, (20 * batteryPct) / 100);
        fillRoundedRect(r, px + 117, py + 15, fillW, 8, 1,
                        batteryPct > 20 ? th.textPrimary : SDL_Color{220, 75, 75, 255}, alphaMul);
        drawText(r, fontSm, std::to_string(batteryPct) + "%", px + 146, py + 10, th.textPrimary);
    }

    void renderAndroidGrid(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontMd, TTF_Font* fontSm,
                           const ThemeColors& th, const std::vector<AppItem>& items, int startY, int clipH) {
        SDL_Rect clip{0, startY - 6, 640, clipH + 12};
        SDL_RenderSetClipRect(r, &clip);

        int startX = 28, cardSize = 132, gap = 16;
        int col = 0, row = 0;
        int scrollOffset = static_cast<int>(scrollY.current);

        for (int i = 0; i < (int)items.size(); ++i) {
            int span = std::min(2, items[i].spanX);
            if (col + span > 4) { col = 0; row++; }

            int baseW = cardSize * span + gap * (span - 1);
            int baseH = cardSize;
            int bx = startX + col * (cardSize + gap);
            int by = startY + row * (cardSize + gap) - scrollOffset;

            if (by + baseH >= startY - 20 && by <= startY + clipH + 20) {
                float s = (i < 128) ? cardScales[i].current : 1.0f;
                int cw = static_cast<int>(baseW * s);
                int ch = static_cast<int>(baseH * s);
                int cx = bx - (cw - baseW) / 2;
                int cy = by - (ch - baseH) / 2;

                bool focused = (dockIdx == -1 && i == selectedIdx);
                if (focused) drawSoftShadow(r, cx - 2, cy - 2, cw + 4, ch + 4, 24, th.focusGlow);
                else drawSoftShadow(r, cx, cy, cw, ch, 22, th.shadow);

                fillRoundedRect(r, cx, cy, cw, ch, 22, th.cardBg);
                drawRoundedRectBorder(r, cx, cy, cw, ch, 22, focused ? 3 : 2,
                                      focused ? th.focusBorder : th.cardBorder);

                const std::string& imgPath = !items[i].coverPath.empty() ? items[i].coverPath : items[i].iconPath;
                SDL_Texture* tex = texCache.get(r, imgPath);
                if (tex) {
                    SDL_Rect dst{cx + 10, cy + 10, cw - 20, ch - 34};
                    SDL_RenderCopy(r, tex, nullptr, &dst);
                } else {
                    drawText(r, fontMd, items[i].title, cx + cw / 2, cy + ch / 2 - 8, th.textPrimary, true, true);
                }

                // Always show compact Android-style label at bottom of card
                std::string shortTitle = items[i].title;
                if (shortTitle.size() > 14) shortTitle = shortTitle.substr(0, 13) + ".";
                fillRoundedRect(r, cx + 8, cy + ch - 24, cw - 16, 18, 9,
                                focused ? SDL_Color{220, 238, 255, 245} : SDL_Color{245, 249, 255, 220});
                drawText(r, fontSm, shortTitle, cx + cw / 2, cy + ch - 15, th.textPrimary, true, true);
            }

            col += span;
            if (col >= 4) { col = 0; row++; }
        }
        SDL_RenderSetClipRect(r, nullptr);
    }

    void render(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm,
                const ThemeColors& th, const std::vector<AppItem>& allItems, const std::string& assetsRoot) {
        (void)fontLg;
        auto items = filteredItems(allItems);

        // Filter pills: All | Games | Emulators | Apps
        const char* tabs[] = {"All", "Games", "Emulators", "Apps"};
        int widths[] = {64, 78, 102, 68};
        int tx = 148;
        for (int t = 0; t < 4; ++t) {
            bool active = (static_cast<int>(filter) == t);
            int tw = widths[t], thH = 30;
            if (active) {
                drawSoftShadow(r, tx, 56, tw, thH, 15, th.shadow);
                fillRoundedRect(r, tx, 56, tw, thH, 15, th.cardBg);
                drawRoundedRectBorder(r, tx, 56, tw, thH, 15, 2, th.cardBorder);
            }
            drawText(r, fontSm, tabs[t], tx + tw / 2, 56 + thH / 2,
                     active ? th.textPrimary : th.textMuted, true, true);
            tx += tw + 8;
        }

        if (editMode) {
            drawText(r, fontSm, "EDIT HOME", 26, 63, {45, 125, 210, 255});
        }

        renderAndroidGrid(r, texCache, fontMd, fontSm, th, items, 98, 296);

        // Bottom Dock
        int dx = 178, dy = 408, dw = 284, dh = 54;
        drawSoftShadow(r, dx, dy, dw, dh, 27, th.shadow);
        fillRoundedRect(r, dx, dy, dw, dh, 27, th.cardBg);
        drawRoundedRectBorder(r, dx, dy, dw, dh, 27, 2, th.cardBorder);

        const std::string dockIcons[5] = {
            assetsRoot + "/icons/icon_home.png",
            assetsRoot + "/icons/icon_ports.png",
            assetsRoot + "/icons/icon_emulators.png",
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

        int ex = 496, ey = 418, ew = 124, eh = 34;
        bool eFocus = (dockIdx == 5 || editMode);
        drawSoftShadow(r, ex, ey, ew, eh, 17, th.shadow);
        fillRoundedRect(r, ex, ey, ew, eh, 17, eFocus ? SDL_Color{224, 240, 255, 255} : th.cardBg);
        drawRoundedRectBorder(r, ex, ey, ew, eh, 17, eFocus ? 2 : 1, eFocus ? th.focusBorder : th.cardBorder);
        drawText(r, fontSm, editMode ? "Done" : "Edit home", ex + ew / 2, ey + eh / 2, th.textPrimary, true, true);
    }
};

} // namespace madora
