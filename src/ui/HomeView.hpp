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
    int dockIdx = -1;   // -1 = grid/widgets focused, 0..4 = dock icons, 5 = Edit home
    int widgetIdx = -1; // -1 = not on top widgets, 0 = Jump Back In, 1 = Mini Music
    bool editMode = false;
    int grabIdx = -1; // Selected card index currently grabbed in editMode
    int iconSizeMode = 1; // 0=Small(5 cols), 1=Normal(4 cols), 2=Large(3 cols)

    int colsCount() const {
        return (iconSizeMode == 0) ? 5 : ((iconSizeMode == 2) ? 3 : 4);
    }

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
            if (filter == HomeFilter::All) {
                out.push_back(item);
            } else if (filter == HomeFilter::Ports &&
                       (item.kind == ItemKind::PortGame || item.kind == ItemKind::PortsHub)) {
                out.push_back(item);
            } else if (filter == HomeFilter::Emulators &&
                       item.kind == ItemKind::EmulatorSystem) {
                out.push_back(item);
            }
        }
        return out;
    }

    void update(float dt, int itemCount) {
        scrollY.update(dt);
        for (int i = 0; i < 128 && i < itemCount; ++i) {
            cardScales[i].target = (dockIdx == -1 && widgetIdx == -1 && i == selectedIdx) ? 1.055f : 1.0f;
            cardScales[i].update(dt);
        }
    }

    void ensureVisible(int idx) {
        int cols = colsCount();
        int cardSize = (iconSizeMode == 0) ? 104 : ((iconSizeMode == 2) ? 180 : 132);
        int gap = (iconSizeMode == 0) ? 14 : ((iconSizeMode == 2) ? 18 : 16);
        int row = idx / cols;
        int cellH = cardSize + gap;
        int targetTop = row * cellH;
        int viewH = 296;
        if (targetTop < static_cast<int>(scrollY.target)) {
            scrollY.target = static_cast<float>(targetTop);
        } else if (targetTop + cardSize > static_cast<int>(scrollY.target) + viewH) {
            scrollY.target = static_cast<float>(targetTop + cardSize - viewH);
        }
        if (scrollY.target < 0.0f) scrollY.target = 0.0f;
    }

    void renderTopBar(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontLg, TTF_Font* fontSm,
                      const ThemeColors& th, const std::string& assetsRoot,
                      const std::string& clockStr, int batteryPct, bool wifiOn, float alphaMul = 1.0f) {
        bool isDark = (th.bgTop.r < 128);
        SDL_Texture* wm = texCache.get(r, assetsRoot + (isDark ? "/icons/madora_wordmark_light.png" : "/icons/madora_wordmark.png"));
        if (wm) {
            SDL_SetTextureAlphaMod(wm, static_cast<Uint8>(255 * alphaMul));
            SDL_Rect dst{32, 20, 120, 18};
            SDL_RenderCopy(r, wm, nullptr, &dst);
        } else {
            drawText(r, fontLg, "madora", 32, 12, th.textPrimary, false, false, alphaMul);
        }

        int px = 408, py = 12, pw = 200, ph = 36;
        GlassCache::drawGlass(r, px, py, pw, ph, 18, false, th, alphaMul);

        SDL_Color wifiCol = wifiOn ? SDL_Color{56, 172, 118, 255} : th.textMuted;
        fillRoundedRect(r, px + 18, py + 14, 8, 8, 4, wifiCol, alphaMul);
        drawText(r, fontSm, clockStr, px + 40, py + 9, th.textPrimary, false, false, alphaMul);

        // Minimal battery bar + percentage
        fillRoundedRect(r, px + 114, py + 11, 24, 14, 4, {218, 228, 240, 255}, alphaMul);
        int fillW = std::max(3, (20 * batteryPct) / 100);
        fillRoundedRect(r, px + 116, py + 13, fillW, 10, 3,
                        batteryPct > 20 ? SDL_Color{58, 174, 120, 255} : SDL_Color{225, 82, 82, 255}, alphaMul);
        drawText(r, fontSm, std::to_string(batteryPct) + "%", px + 146, py + 9, th.textPrimary, false, false, alphaMul);
    }

    void renderAndroidGrid(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontMd, TTF_Font* fontSm,
                           const ThemeColors& th, const std::vector<AppItem>& items, int startY, int clipH) {
        SDL_Rect clip{0, startY - 8, 640, clipH + 16};
        SDL_RenderSetClipRect(r, &clip);

        const int cols = colsCount();
        const int cardSize = (iconSizeMode == 0) ? 104 : ((iconSizeMode == 2) ? 180 : 132);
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

                bool focused = (dockIdx == -1 && widgetIdx == -1 && i == selectedIdx);
                bool grabbed = (editMode && i == grabIdx);
                GlassCache::drawGlass(r, cx, cy, cw, ch, (iconSizeMode == 0) ? 20 : 24, focused || grabbed, th);

                const std::string& imgPath = !items[i].coverPath.empty() ? items[i].coverPath : items[i].iconPath;
                SDL_Texture* tex = texCache.get(r, imgPath);
                if (tex) {
                    SDL_SetTextureAlphaMod(tex, 255);
                    if (items[i].kind == ItemKind::CustomWidget) {
                        SDL_Rect dst{cx + 8, cy + 8, cw - 16, ch - 16};
                        SDL_RenderCopy(r, tex, nullptr, &dst);
                    } else {
                        int iconSz = (cw * 56) / 100;
                        SDL_Rect dst{cx + (cw - iconSz) / 2, cy + (ch - iconSz) / 2 - 10, iconSz, iconSz};
                        SDL_RenderCopy(r, tex, nullptr, &dst);
                    }
                } else {
                    drawText(r, fontMd, items[i].title, cx + cw / 2, cy + ch / 2 - 10, th.textPrimary, true, true);
                }

                if (items[i].kind != ItemKind::CustomWidget) {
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
                const std::vector<std::string>& recentIds = {}, const std::string& trackTitle = "", bool musicPaused = false) {
        (void)fontLg;
        auto items = filteredItems(allItems, recentIds);

        // Filter pills centered symmetrically: All | Continue | Ports | Emulators
        const char* tabs[] = {"All", "Continue", "Ports", "Emulators"};
        int widths[] = {58, 92, 68, 98};
        int totalW = 58 + 92 + 68 + 98 + 3 * 8;
        int tx = (640 - totalW) / 2;
        for (int t = 0; t < 4; ++t) {
            bool active = (static_cast<int>(filter) == t);
            int tw = widths[t], thH = 30;
            if (active) {
                GlassCache::drawGlass(r, tx, 56, tw, thH, 15, false, th);
            }
            drawText(r, fontSm, tabs[t], tx + tw / 2, 56 + thH / 2,
                     active ? th.textPrimary : th.textMuted, true, true);
            tx += tw + 8;
        }

        if (editMode) {
            std::string msg = (grabIdx >= 0) ? "EDIT: A Drop" : "EDIT: A Grab | L1/R1 Size";
            drawText(r, fontSm, msg, 32, 63, th.focusBorder);
        }

        int gridStartY = 98;
        int gridClipH = 296;

        // Top 2x1 Live Widgets Row on All tab (matching Switch/Flipnote Studio layout)
        if (filter == HomeFilter::All && !editMode) {
            int scrollOff = static_cast<int>(scrollY.current);
            int wy = 98 - scrollOff;
            if (wy + 108 >= 90) {
                SDL_Rect wclip{0, 92, 640, 304};
                SDL_RenderSetClipRect(r, &wclip);

                // Widget 0: Jump back in!
                bool w0Focus = (dockIdx == -1 && widgetIdx == 0);
                GlassCache::drawGlass(r, 32, wy, 280, 108, 22, w0Focus, th);
                const AppItem* recentItem = nullptr;
                if (!recentIds.empty()) {
                    for (const auto& it : allItems) {
                        if (it.id == recentIds[0]) { recentItem = &it; break; }
                    }
                }
                std::string rIcon = recentItem ? (!recentItem->coverPath.empty() ? recentItem->coverPath : recentItem->iconPath)
                                               : (assetsRoot + "/icons/glyph_ports.png");
                SDL_Texture* rTex = texCache.get(r, rIcon);
                if (rTex) {
                    SDL_Rect rdst{46, wy + 14, 80, 80};
                    SDL_RenderCopy(r, rTex, nullptr, &rdst);
                }
                std::string rTitle = recentItem ? recentItem->title : "PortMaster";
                if (rTitle.size() > 14) rTitle = rTitle.substr(0, 13) + ".";
                drawText(r, fontMd, rTitle, 138, wy + 22, th.textPrimary);
                GlassCache::drawGlass(r, 138, wy + 56, 154, 34, 17, false, th);
                drawText(r, fontSm, "(A) Jump back in!", 215, wy + 73, th.textPrimary, true, true);

                // Widget 1: Live Mini Music Player
                bool w1Focus = (dockIdx == -1 && widgetIdx == 1);
                GlassCache::drawGlass(r, 328, wy, 280, 108, 22, w1Focus, th);
                SDL_Texture* mTex = texCache.get(r, assetsRoot + "/icons/glyph_music.png");
                if (mTex) {
                    SDL_Rect mdst{342, wy + 14, 80, 80};
                    SDL_RenderCopy(r, mTex, nullptr, &mdst);
                }
                std::string tName = trackTitle.empty() ? "Madora Music" : trackTitle;
                if (tName.size() > 15) tName = tName.substr(0, 14) + ".";
                drawText(r, fontMd, tName, 434, wy + 20, th.textPrimary);
                drawText(r, fontSm, musicPaused ? "Paused" : "Playing", 434, wy + 42, th.focusBorder);
                GlassCache::drawGlass(r, 434, wy + 62, 154, 30, 15, false, th);
                drawText(r, fontSm, musicPaused ? "▶  Play" : "❚❚  Pause", 511, wy + 77, th.textPrimary, true, true);

                SDL_RenderSetClipRect(r, nullptr);
            }
            gridStartY = 220;
            gridClipH = 176;
        }

        if (items.empty() && filter == HomeFilter::Continue) {
            drawText(r, fontMd, "No recent games yet. Launch a Port or ROM!", 320, 230, th.textMuted, true, true);
        } else {
            renderAndroidGrid(r, texCache, fontMd, fontSm, th, items, gridStartY, gridClipH);
        }

        // Bottom Dock (centered frosted pill)
        int dx = 178, dy = 408, dw = 284, dh = 52;
        GlassCache::drawGlass(r, dx, dy, dw, dh, 26, false, th);

        const std::string dockIcons[5] = {
            assetsRoot + "/icons/glyph_home.png",
            assetsRoot + "/icons/glyph_ports.png",
            assetsRoot + "/icons/glyph_music.png",
            assetsRoot + "/icons/glyph_files.png",
            assetsRoot + "/icons/glyph_settings.png"
        };
        for (int d = 0; d < 5; ++d) {
            int ix = dx + 18 + d * 52;
            int iy = dy + 8;
            bool dFocus = (dockIdx == d);
            if (dFocus) {
                GlassCache::drawGlass(r, ix - 4, iy - 4, 44, 44, 14, true, th, 1.0f, {226, 242, 255, 250});
            }
            SDL_Texture* itex = texCache.get(r, dockIcons[d]);
            if (itex) {
                SDL_SetTextureAlphaMod(itex, 255);
                SDL_Rect dst{ix, iy, 36, 36};
                SDL_RenderCopy(r, itex, nullptr, &dst);
            }
        }

        // Right pill: Edit home
        int ex = 492, ey = 416, ew = 116, eh = 36;
        bool eFocus = (dockIdx == 5 || editMode);
        GlassCache::drawGlass(r, ex, ey, ew, eh, 18, eFocus, th);
        drawText(r, fontSm, editMode ? "Done" : "Edit home", ex + ew / 2, ey + eh / 2, th.textPrimary, true, true);
    }
};

} // namespace madora
