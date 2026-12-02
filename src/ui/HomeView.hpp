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
    HomeFilter filter = HomeFilter::Home;
    int selectedIdx = 0;
    int dockIdx = -1;     // -1 = grid/top, 0..4 = dock icons, 5 = Edit home
    int profileFocus = 0; // 1 = top-left circular profile button focused
    bool editMode = false;
    int grabIdx = -1;
    int iconSizeMode = 1; // 0=Small(5 cols), 1=Normal(4 cols), 2=Large(3 cols)

    AnimValue scrollY;
    AnimValue cardScales[128];

    int colsCount() const {
        return (iconSizeMode == 0) ? 5 : ((iconSizeMode == 2) ? 3 : 4);
    }

    void initAnims() {
        scrollY.snap(0.0f);
        scrollY.speed = 14.0f;
        for (auto& a : cardScales) {
            a.snap(1.0f);
            a.speed = 16.0f;
        }
    }

    std::vector<AppItem> filteredItems(const std::vector<AppItem>& all, const std::vector<std::string>& recentIds = {}) const {
        std::vector<AppItem> out;
        if (filter == HomeFilter::Continue) {
            for (const auto& rid : recentIds) {
                for (const auto& item : all) {
                    if (item.id == rid) { out.push_back(item); break; }
                }
            }
            return out;
        }
        for (const auto& item : all) {
            if (filter == HomeFilter::Home) {
                if (item.kind != ItemKind::EmulatorSystem) out.push_back(item);
            } else if (filter == HomeFilter::Emus) {
                if (item.kind == ItemKind::EmulatorSystem) out.push_back(item);
            } else if (filter == HomeFilter::Ports) {
                if (item.kind == ItemKind::PortGame || item.kind == ItemKind::PortsHub) out.push_back(item);
            }
        }
        return out;
    }

    void update(float dt, int itemCount) {
        scrollY.update(dt);
        for (int i = 0; i < 128 && i < itemCount; ++i) {
            cardScales[i].target = (dockIdx == -1 && !profileFocus && i == selectedIdx) ? 1.055f : 1.0f;
            cardScales[i].update(dt);
        }
    }

    void ensureVisible(int idx) {
        int cols = colsCount();
        int cardSize = (iconSizeMode == 0) ? 104 : ((iconSizeMode == 2) ? 176 : 132);
        int gap = (iconSizeMode == 0) ? 14 : ((iconSizeMode == 2) ? 18 : 16);
        int row = idx / cols;
        int cellH = cardSize + gap;
        int targetTop = row * cellH;
        int viewH = 196;
        if (targetTop < static_cast<int>(scrollY.target)) {
            scrollY.target = static_cast<float>(targetTop);
        } else if (targetTop + cardSize > static_cast<int>(scrollY.target) + viewH) {
            scrollY.target = static_cast<float>(targetTop + cardSize - viewH);
        }
        if (scrollY.target < 0.0f) scrollY.target = 0.0f;
    }

    void renderTopBar(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontLg, TTF_Font* fontSm,
                      const ThemeColors& th, const std::string& assetsRoot,
                      const std::string& activeUser, const std::string& clockStr,
                      int batteryPct, bool wifiOn, float alphaMul = 1.0f) {
        (void)texCache; (void)assetsRoot;
        // r1 / r2 shoulder hint pills matching 8.png & 9.png
        GlassCache::drawGlass(r, 16, 10, 56, 26, 13, false, th, alphaMul);
        drawText(r, fontSm, "r1", 44, 23, th.textPrimary, true, true, alphaMul);

        GlassCache::drawGlass(r, 568, 10, 56, 26, 13, false, th, alphaMul);
        drawText(r, fontSm, "r2", 596, 23, th.textPrimary, true, true, alphaMul);

        // Circular user profile button ("m" / user initial) matching 8.png
        GlassCache::drawGlass(r, 24, 52, 48, 48, 24, profileFocus == 1, th, alphaMul);
        std::string init = activeUser.empty() ? "m" : activeUser.substr(0, 1);
        drawText(r, fontLg, init, 48, 76, th.textPrimary, true, true, alphaMul);

        // Bottom-left clock & Bottom-right Wi-Fi + Battery matching 8.png & 9.png
        drawText(r, fontSm, clockStr, 26, 452, th.textPrimary, false, false, alphaMul);
        SDL_Color wifiCol = wifiOn ? SDL_Color{56, 172, 118, 255} : th.textMuted;
        fillRoundedRect(r, 540, 456, 8, 8, 4, wifiCol, alphaMul);
        fillRoundedRect(r, 556, 453, 24, 14, 4, th.cardBorder, alphaMul);
        int fillW = std::max(3, (20 * batteryPct) / 100);
        fillRoundedRect(r, 558, 455, fillW, 10, 3,
                        batteryPct > 20 ? SDL_Color{58, 174, 120, 255} : SDL_Color{225, 82, 82, 255}, alphaMul);
        drawText(r, fontSm, std::to_string(batteryPct) + "%", 586, 452, th.textPrimary, false, false, alphaMul);
    }

    void renderAndroidGrid(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontMd, TTF_Font* fontSm,
                           const ThemeColors& th, const std::vector<AppItem>& items, int startY, int clipH) {
        SDL_Rect clip{0, startY - 8, 640, clipH + 16};
        SDL_RenderSetClipRect(r, &clip);

        const int cols = colsCount();
        const int cardSize = (iconSizeMode == 0) ? 104 : ((iconSizeMode == 2) ? 176 : 132);
        const int gap = (iconSizeMode == 0) ? 14 : ((iconSizeMode == 2) ? 18 : 16);
        const int startX = 32;
        int col = 0, row = 0;
        int scrollOffset = static_cast<int>(scrollY.current);

        for (int i = 0; i < (int)items.size(); ++i) {
            int span = std::min(2, items[i].spanX);
            if (col + span > cols) { col = 0; row++; }

            int baseW = cardSize * span + gap * (span - 1);
            int baseH = cardSize;
            int bx = startX + col * (cardSize + gap);
            int by = startY + row * (cardSize + gap) - scrollOffset;

            if (by + baseH >= startY - 24 && by <= startY + clipH + 24) {
                float s = (i < 128) ? cardScales[i].current : 1.0f;
                int cw = static_cast<int>(baseW * s);
                int ch = static_cast<int>(baseH * s);
                int cx = bx - (cw - baseW) / 2;
                int cy = by - (ch - baseH) / 2;

                bool focused = (dockIdx == -1 && !profileFocus && i == selectedIdx);
                bool grabbed = (editMode && i == grabIdx);
                GlassCache::drawGlass(r, cx, cy, cw, ch, (iconSizeMode == 0) ? 20 : 24, focused || grabbed, th);

                const std::string& imgPath = !items[i].coverPath.empty() ? items[i].coverPath : items[i].iconPath;
                SDL_Texture* tex = texCache.get(r, imgPath);
                if (tex) {
                    SDL_SetTextureAlphaMod(tex, 255);
                    if (!items[i].coverPath.empty() || items[i].kind == ItemKind::CustomWidget) {
                        SDL_Rect dst{cx + 8, cy + 8, cw - 16, ch - 16};
                        SDL_RenderCopy(r, tex, nullptr, &dst);
                    } else {
                        int iconSz = (cw * 58) / 100;
                        SDL_Rect dst{cx + (cw - iconSz) / 2, cy + (ch - iconSz) / 2 - 8, iconSz, iconSz};
                        SDL_RenderCopy(r, tex, nullptr, &dst);
                    }
                } else {
                    drawText(r, fontMd, items[i].title, cx + cw / 2, cy + ch / 2 - 8, th.textPrimary, true, true);
                }

                if (items[i].kind != ItemKind::CustomWidget && items[i].coverPath.empty()) {
                    std::string shortTitle = items[i].title;
                    int maxChars = (iconSizeMode == 0) ? 10 : ((iconSizeMode == 2) ? 18 : 14);
                    if ((int)shortTitle.size() > maxChars) shortTitle = shortTitle.substr(0, maxChars - 1) + ".";
                    drawText(r, fontSm, shortTitle, cx + cw / 2, cy + ch - 18,
                             focused ? th.textPrimary : th.textMuted, true, true);
                }
            }

            col += span;
            if (col >= cols) { col = 0; row++; }
        }
        SDL_RenderSetClipRect(r, nullptr);
    }

    void render(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm,
                const ThemeColors& th, const std::vector<AppItem>& allItems, const std::string& assetsRoot,
                const std::vector<std::string>& recentIds = {}, const std::string& suspendedTitle = "") {
        (void)fontLg;
        auto items = filteredItems(allItems, recentIds);

        // Center pill tabs matching 8.png & 9.png: Home | Emus | Continue | Ports
        const char* tabs[] = {"Home", "Emus", "Continue", "Ports"};
        int widths[] = {76, 76, 88, 68};
        int totalW = 76 + 76 + 88 + 68 + 3 * 8;
        int tx = (640 - totalW) / 2;
        for (int t = 0; t < 4; ++t) {
            bool active = (static_cast<int>(filter) == t);
            int tw = widths[t], thH = 30;
            if (active) GlassCache::drawGlass(r, tx, 58, tw, thH, 15, false, th);
            drawText(r, fontSm, tabs[t], tx + tw / 2, 58 + thH / 2,
                     active ? th.textPrimary : th.textMuted, true, true);
            tx += tw + 8;
        }

        if (!suspendedTitle.empty()) {
            drawText(r, fontSm, "Suspended: " + suspendedTitle, 320, 102, th.focusBorder, true, true);
        } else if (editMode) {
            std::string msg = (grabIdx >= 0) ? "EDIT: A Drop" : "EDIT: A Grab | L1/R1 Size";
            drawText(r, fontSm, msg, 320, 102, th.focusBorder, true, true);
        }

        renderAndroidGrid(r, texCache, fontMd, fontSm, th, items, 126, 200);

        // Bottom Dock matching 8.png & 9.png
        int dx = 174, dy = 344, dw = 292, dh = 54;
        GlassCache::drawGlass(r, dx, dy, dw, dh, 27, false, th);

        const std::string dockIcons[5] = {
            assetsRoot + "/icons/glyph_home.png",
            assetsRoot + "/icons/glyph_ports.png",
            assetsRoot + "/icons/glyph_music.png",
            assetsRoot + "/icons/glyph_files.png",
            assetsRoot + "/icons/glyph_settings.png"
        };
        for (int d = 0; d < 5; ++d) {
            int ix = dx + 18 + d * 54;
            int iy = dy + 8;
            bool dFocus = (dockIdx == d);
            if (dFocus) {
                GlassCache::drawGlass(r, ix - 4, iy - 4, 44, 44, 14, true, th);
            }
            SDL_Texture* itex = texCache.get(r, dockIcons[d]);
            if (itex) {
                SDL_SetTextureAlphaMod(itex, 255);
                SDL_Rect dst{ix, iy, 36, 36};
                SDL_RenderCopy(r, itex, nullptr, &dst);
            }
        }

        int ex = 496, ey = 382, ew = 122, eh = 34;
        bool eFocus = (dockIdx == 5 || editMode);
        GlassCache::drawGlass(r, ex, ey, ew, eh, 17, eFocus, th);
        drawText(r, fontSm, editMode ? "Done" : "Edit home", ex + ew / 2, ey + eh / 2, th.textPrimary, true, true);
    }
};

} // namespace madora
