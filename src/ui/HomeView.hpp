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
#include <algorithm>

namespace madora {

class HomeView {
public:
    HomeFilter filter = HomeFilter::Home;
    int selectedIdx = 0;
    int dockIdx = -1;     // -1 = carousel/top, 0..4 = dock icons, 5 = Edit home
    int profileFocus = 0; // 1 = top-left circular profile button focused
    int libraryFilterIdx = 0; // 0=library, 1=recent, 2=apps
    int filterFocus = -1;
    bool editMode = false;
    int grabIdx = -1;
    int iconSizeMode = 1; // 0=Small, 1=Normal, 2=Large

    AnimValue scrollX;
    AnimValue drawerScrollY;
    AnimValue bgFade;
    AnimValue oldBgFade;
    std::string activeBgPath;
    std::string previousBgPath;
    std::string detailItemId;
    int detailPreviousIndex = -1;
    float detailSlideDirection = 1.0f;
    float detailSlideProgress = 1.0f;
    float bgSlideDirection = 1.0f;
    float bgSlideProgress = 1.0f;
    AnimValue cardScales[128];
    AnimValue cardLifts[128];

    void initAnims() {
        scrollX.snap(0.0f);
        scrollX.speed = 38.0f;
        drawerScrollY.snap(0.0f);
        drawerScrollY.speed = 38.0f;
        bgFade.snap(0.0f);
        bgFade.speed = 18.0f;
        oldBgFade.snap(0.0f);
        oldBgFade.speed = 18.0f;
        for (int i = 0; i < 128; ++i) {
            cardScales[i].snap(1.0f);
            cardScales[i].speed = 36.0f;
            cardLifts[i].snap(0.0f);
            cardLifts[i].speed = 34.0f;
        }
    }

    std::vector<AppItem> filteredItems(const std::vector<AppItem>& all,
                                       const std::vector<std::string>& pinnedIds = {},
                                       const std::vector<std::string>& recentIds = {}) const {
        std::vector<AppItem> out;
        for (const auto& item : all) {
            if (filter == HomeFilter::Home) {
                // Keep the Apps drawer first; every other tile must be pinned by this profile.
                const bool pinned = item.id == "apps_drawer" ||
                    (std::find(pinnedIds.begin(), pinnedIds.end(), item.id) != pinnedIds.end() && item.kind != ItemKind::EmulatorSystem);
                const bool recent = std::find(recentIds.begin(), recentIds.end(), item.id) != recentIds.end() &&
                                    (item.kind == ItemKind::RomGame || item.kind == ItemKind::PortGame);
                const bool app = item.kind == ItemKind::SystemApp || item.kind == ItemKind::StoreApp ||
                                 item.kind == ItemKind::PortsHub || item.kind == ItemKind::CustomWidget || item.kind == ItemKind::UserFolder;
                if ((libraryFilterIdx == 0 && pinned) || (libraryFilterIdx == 1 && pinned && recent) ||
                    (libraryFilterIdx == 2 && pinned && app)) out.push_back(item);
            } else if (filter == HomeFilter::Emus) {
                if (item.kind == ItemKind::EmulatorSystem) {
                    out.push_back(item);
                }
            }
        }
        return out;
    }

    void ensureVisible(int idx, int totalCount) {
        if (totalCount <= 0) { scrollX.target = 0.0f; return; }
        int cardSize = (iconSizeMode == 0) ? 112 : ((iconSizeMode == 2) ? 164 : 136);
        int gap = 18;
        int step = cardSize + gap;
        int centerPos = idx * step + cardSize / 2;
        float desired = static_cast<float>(centerPos - 320);
        float maxScroll = std::max(0.0f, static_cast<float>(totalCount * step - gap - 560));
        scrollX.target = std::max(0.0f, std::min(maxScroll, desired));
    }

    void update(float dt, int itemCount, const std::vector<AppItem>& visibleItems) {
        scrollX.update(dt);
        drawerScrollY.update(dt);
        bgFade.update(dt);
        oldBgFade.update(dt);
        if (oldBgFade.current <= 0.01f && oldBgFade.target <= 0.0f) previousBgPath.clear();

        if (dockIdx == -1 && !profileFocus && selectedIdx >= 0 && selectedIdx < static_cast<int>(visibleItems.size())) {
            const std::string& selectedId = visibleItems[selectedIdx].id;
            if (selectedId != detailItemId) {
                if (detailPreviousIndex >= 0) {
                    int step = selectedIdx - detailPreviousIndex;
                    const int midpoint = static_cast<int>(visibleItems.size()) / 2;
                    if (step > midpoint || step < -midpoint)
                        step = step > 0 ? -1 : 1;
                    detailSlideDirection = step >= 0 ? 1.0f : -1.0f;
                }
                detailItemId = selectedId;
                detailPreviousIndex = selectedIdx;
                detailSlideProgress = 0.0f;
            } else {
                detailPreviousIndex = selectedIdx;
            }
        }
        detailSlideProgress = std::min(1.0f, detailSlideProgress + dt * 8.5f);
        bgSlideProgress = std::min(1.0f, bgSlideProgress + dt * 7.2f);

        for (int i = 0; i < 128 && i < itemCount; ++i) {
            bool foc = (dockIdx == -1 && !profileFocus && i == selectedIdx);
            cardScales[i].target = foc ? 1.10f : 1.0f;
            cardLifts[i].target = foc ? -10.0f : 0.0f;
            cardScales[i].update(dt);
            cardLifts[i].update(dt);
        }

        // Dynamic background crossfade when focused card changes
        std::string nextBg;
        if (dockIdx == -1 && !profileFocus && selectedIdx >= 0 && selectedIdx < (int)visibleItems.size()) {
            if (!visibleItems[selectedIdx].bgPath.empty()) nextBg = visibleItems[selectedIdx].bgPath;
            else if (!visibleItems[selectedIdx].coverPath.empty()) nextBg = visibleItems[selectedIdx].coverPath;
        }
        if (nextBg != activeBgPath) {
            previousBgPath = activeBgPath;
            oldBgFade.snap(bgFade.current);
            oldBgFade.target = 0.0f;
            activeBgPath = nextBg;
            bgFade.snap(0.0f);
            bgFade.target = nextBg.empty() ? 0.0f : 1.0f;
            bgSlideDirection = detailSlideDirection;
            bgSlideProgress = 0.0f;
        }
    }

    void ensureDrawerVisible(int index, int itemCount, int columns = 4) {
        const int rowHeight = 108;
        const int viewportHeight = 312;
        if (itemCount <= 0) { drawerScrollY.target = 0.0f; return; }
        int row = index / columns;
        float top = static_cast<float>(row * rowHeight);
        float bottom = top + rowHeight;
        float current = drawerScrollY.target;
        if (top < current) current = top;
        else if (bottom > current + viewportHeight) current = bottom - viewportHeight;
        int rows = (itemCount + columns - 1) / columns;
        float maxScroll = std::max(0.0f, static_cast<float>(rows * rowHeight - viewportHeight));
        drawerScrollY.target = std::max(0.0f, std::min(maxScroll, current));
    }

    void renderDynamicBackground(SDL_Renderer* r, TextureCache& texCache, const ThemeColors& th) {
        const float p = easeOutCubic(bgSlideProgress);
        auto drawLayer = [&](const std::string& path, float opacity, int offsetX) {
            if (path.empty() || opacity <= 0.01f) return;
            SDL_Texture* bg = texCache.get(r, path);
            if (!bg) return;
            SDL_SetTextureAlphaMod(bg, static_cast<Uint8>(std::max(0.0f, std::min(195.0f, opacity * 195.0f))));
            SDL_Rect dst{offsetX - 24, 0, 688, 480};
            SDL_RenderCopy(r, bg, nullptr, &dst);
            SDL_SetTextureAlphaMod(bg, 255);
        };
        const int outOff = static_cast<int>(-bgSlideDirection * 42.0f * p);
        const int inOff = static_cast<int>(bgSlideDirection * 42.0f * (1.0f - p));
        drawLayer(previousBgPath, oldBgFade.current, outOff);
        drawLayer(activeBgPath, bgFade.current, inOff);
        float veil = std::max(bgFade.current, oldBgFade.current);
        if (veil > 0.01f) fillRoundedRect(r, 0, 0, 640, 480, 0, th.bgTop, 0.16f * veil);
    }

    void renderLibraryGrid(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontTitle, TTF_Font* fontUi,
                           const ThemeColors& th, const std::vector<AppItem>& items, int selected,
                           const std::string& assetsRoot, float alpha = 1.0f) {
        drawText(r, fontTitle, "Todas las aplicaciones", 320, 78, th.textPrimary, true, true, alpha);
        drawText(r, fontUi, "A Abrir   ·   Y Fijar en Home   ·   B Volver", 320, 103,
                 th.textMuted, true, true, alpha);

        const int columns = 4;
        const int rowHeight = 108;
        const int startY = 120;
        const int startX = 34;
        const int cellWidth = 146;
        const int cardWidth = 134;
        const int cardHeight = 98;
        const int iconSize = 56;
        const int totalRows = (static_cast<int>(items.size()) + columns - 1) / columns;
        const int viewportHeight = 312;
        const float maxScroll = std::max(0.0f, static_cast<float>(totalRows * rowHeight - viewportHeight));

        SDL_Rect clip{0, startY - 2, 640, viewportHeight + 4};
        SDL_RenderSetClipRect(r, &clip);
        int first = std::max(0, static_cast<int>(drawerScrollY.current / rowHeight) * columns - columns);
        int last = std::min(static_cast<int>(items.size()), first + 5 * columns);
        for (int i = first; i < last; ++i) {
            int row = i / columns;
            int col = i % columns;
            int x = startX + col * cellWidth;
            int y = startY + row * rowHeight - static_cast<int>(drawerScrollY.current);
            bool focused = i == selected;
            MadoraDesignEngine::drawPanel(r, x, y, cardWidth, cardHeight, 20, focused, th, alpha);

            SDL_Texture* icon = texCache.getRounded(r, !items[i].coverPath.empty() ? items[i].coverPath : items[i].iconPath, 0.18f);
            if (icon) {
                SDL_SetTextureAlphaMod(icon, 255);
                SDL_Rect dst{x + (cardWidth - iconSize) / 2, y + 7, iconSize, iconSize};
                SDL_RenderCopy(r, icon, nullptr, &dst);
            } else {
                drawText(r, fontTitle, items[i].title, x + cardWidth / 2, y + 36,
                         th.textPrimary, true, true, alpha);
            }

            std::string label = items[i].title;
            if (label.size() > 18) label = label.substr(0, 15) + "...";
            drawText(r, fontUi, label, x + cardWidth / 2, y + 82,
                     focused ? th.textPrimary : th.textMuted, true, true, alpha);
        }
        SDL_RenderSetClipRect(r, nullptr);

        if (maxScroll > 0.0f) {
            const int trackY = startY + 4;
            const int trackH = viewportHeight - 8;
            fillRoundedRect(r, 628, trackY, 4, trackH, 2, th.cardBorder, alpha * 0.55f);
            int thumbH = std::max(28, static_cast<int>(trackH * viewportHeight / (totalRows * rowHeight)));
            int thumbY = trackY + static_cast<int>((trackH - thumbH) * (drawerScrollY.current / maxScroll));
            fillRoundedRect(r, 628, thumbY, 4, thumbH, 2, th.focusBorder, alpha * 0.9f);
        }
        (void)assetsRoot;
    }

    void renderTopBar(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm,
                      const ThemeColors& th, const std::string& assetsRoot,
                      const std::string& activeUser, const std::string& clockStr,
                      int batteryPct, bool wifiOn, const std::string& avatarPath = "", float alphaMul = 1.0f,
                      int notificationCount = 0) {
        (void)assetsRoot;
        // Stitch's compact deck header: profile, library search, quick actions,
        // clock and device status. Keep this to one shallow row on 640x480.
        const int headerY = 12;
        MadoraDesignEngine::drawPanel(r, 14, headerY, 34, 34, 17, profileFocus == 1, th, alphaMul);
        SDL_Texture* avatar = avatarPath.empty() ? nullptr : texCache.getRounded(r, avatarPath, 0.49f);
        if (avatar) {
            SDL_SetTextureAlphaMod(avatar, static_cast<Uint8>(255 * alphaMul));
            SDL_Rect avatarRect{18, headerY + 4, 26, 26};
            SDL_RenderCopy(r, avatar, nullptr, &avatarRect);
        } else {
            std::string init = activeUser.empty() ? "m" : activeUser.substr(0, 1);
            drawText(r, fontMd, init, 31, headerY + 17, th.textPrimary, true, true, alphaMul);
        }

        MadoraDesignEngine::drawPanel(r, 56, headerY, 296, 34, 16, false, th, alphaMul);
        drawText(r, fontSm, "Buscar juegos, géneros o perfiles…", 72, headerY + 10, th.textMuted, false, false, alphaMul);
        const int actionX[] = {360, 402};
        for (int i = 0; i < 2; ++i) MadoraDesignEngine::drawPanel(r, actionX[i], headerY, 34, 34, 13,
                                                           i == 1 && notificationCount > 0, th, alphaMul);
        SDL_Texture* settingsIcon = texCache.get(r, assetsRoot + "/icons/glyph_settings.png");
        if (settingsIcon) { SDL_Rect d{368, headerY + 7, 18, 18}; SDL_RenderCopy(r, settingsIcon, nullptr, &d); }
        else drawText(r, fontSm, "⚙", 377, headerY + 17, th.textPrimary, true, true, alphaMul);
        SDL_Color bell = notificationCount > 0 ? th.focusBorder : th.textPrimary;
        setColor(r, bell, alphaMul);
        SDL_Rect bellBody{412, headerY + 9, 14, 17};
        SDL_RenderDrawLine(r, bellBody.x + 2, bellBody.y + 12, bellBody.x + 2, bellBody.y + 7);
        SDL_RenderDrawLine(r, bellBody.x + 2, bellBody.y + 7, bellBody.x + 5, bellBody.y + 3);
        SDL_RenderDrawLine(r, bellBody.x + 5, bellBody.y + 3, bellBody.x + 9, bellBody.y + 3);
        SDL_RenderDrawLine(r, bellBody.x + 9, bellBody.y + 3, bellBody.x + 12, bellBody.y + 7);
        SDL_RenderDrawLine(r, bellBody.x + 12, bellBody.y + 7, bellBody.x + 12, bellBody.y + 12);
        SDL_RenderDrawLine(r, bellBody.x, bellBody.y + 14, bellBody.x + 14, bellBody.y + 14);
        SDL_RenderDrawLine(r, bellBody.x + 5, bellBody.y + 16, bellBody.x + 9, bellBody.y + 16);
        if (notificationCount > 0) fillRoundedRect(r, 423, headerY + 6, 5, 5, 3, th.focusBorder, alphaMul);
        drawText(r, fontSm, clockStr, 462, headerY + 17, th.textPrimary, true, true, alphaMul);
        SDL_Color wifiCol = wifiOn ? SDL_Color{56, 172, 118, 255} : th.textMuted;
        fillRoundedRect(r, 496, headerY + 12, 10, 10, 5, wifiCol, alphaMul);
        fillRoundedRect(r, 514, headerY + 9, 28, 16, 4, th.cardBorder, alphaMul);
        int fillW = std::max(3, (24 * batteryPct) / 100);
        fillRoundedRect(r, 516, headerY + 11, fillW, 12, 3,
                        batteryPct > 20 ? SDL_Color{58, 174, 120, 255} : SDL_Color{225, 82, 82, 255}, alphaMul);
        drawText(r, fontSm, std::to_string(batteryPct) + "%", 576, headerY + 17, th.textPrimary, false, true, alphaMul);
    }

    // Horizontal single-row 60 FPS carousel (matching 8.png & 9.png)
    void renderHorizontalCarousel(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontTitle, TTF_Font* fontMd, TTF_Font* fontSm,
                                  const ThemeColors& th, const std::vector<AppItem>& items, int baseY) {
        const int cardSize = (iconSizeMode == 0) ? 112 : ((iconSizeMode == 2) ? 164 : 136);
        const int gap = 18;
        const int startX = 50;
        int scrollOff = static_cast<int>(scrollX.current);
        const AppItem* focusedItem = nullptr;
        int focusedCenterX = 320;
        int focusedTop = baseY;
        int focusedSize = cardSize;

        for (int i = 0; i < (int)items.size(); ++i) {
            int bx = startX + i * (cardSize + gap) - scrollOff;
            if (bx + cardSize < -40 || bx > 680) continue;

            float s = (i < 128) ? cardScales[i].current : 1.0f;
            int lift = (i < 128) ? static_cast<int>(cardLifts[i].current) : 0;
            int cw = static_cast<int>(cardSize * s);
            int ch = static_cast<int>(cardSize * s);
            int cx = bx - (cw - cardSize) / 2;
            int cy = baseY + lift - (ch - cardSize) / 2;

            bool focused = (dockIdx == -1 && !profileFocus && i == selectedIdx);
            if (focused) {
                focusedItem = &items[i];
                focusedCenterX = cx + cw / 2;
                focusedTop = cy;
                focusedSize = ch;
            }
            bool grabbed = (editMode && i == grabIdx);
            const std::string& imgPath = !items[i].coverPath.empty() ? items[i].coverPath : items[i].iconPath;
            const bool hasArtwork = !items[i].coverPath.empty();
            MadoraDesignEngine::drawPanel(r, cx, cy, cw, ch, 14, focused || grabbed, th);
            SDL_Texture* tex = texCache.getRounded(r, imgPath, 0.18f);
            if (tex) {
                SDL_SetTextureAlphaMod(tex, 255);
                if (hasArtwork || items[i].kind == ItemKind::CustomWidget) {
                    SDL_Rect dst{cx + 8, cy + 8, cw - 16, ch - 16};
                    SDL_RenderCopy(r, tex, nullptr, &dst);
                } else {
                    int iconSz = (cw * 82) / 100;
                    SDL_Rect dst{cx + (cw - iconSz) / 2, cy + (ch - iconSz) / 2, iconSz, iconSz};
                    SDL_RenderCopy(r, tex, nullptr, &dst);
                }
            } else {
                drawText(r, fontTitle, items[i].title, cx + cw / 2, cy + ch / 2, th.textPrimary, true, true);
            }

        }

        if (!focusedItem) return;

        const float open = easeOutCubic(detailSlideProgress);
        const float alpha = 0.98f * open;
        const int plateW = 420, plateH = 60;
        const int plateX = std::max(10, std::min(640 - plateW - 10, focusedCenterX - plateW / 2 +
            static_cast<int>((1.0f - open) * detailSlideDirection * 28.0f)));
        const int plateY = focusedTop + focusedSize - 16 + static_cast<int>((1.0f - open) * 10.0f);

        MadoraDesignEngine::drawPanel(r, plateX, plateY, plateW, plateH, 14, false, th, alpha);

        std::string subtitle;
        const bool pinnedRom = focusedItem->id.rfind("rom_", 0) == 0;
        if (pinnedRom) {
            subtitle = focusedItem->subtitle.empty() ? "Juego" : "Juego · " + focusedItem->subtitle;
        } else {
            switch (focusedItem->kind) {
                case ItemKind::RomGame:
                    subtitle = focusedItem->subtitle.empty() ? "Juego" : "Juego · " + focusedItem->subtitle;
                    break;
                case ItemKind::PortGame:
                    subtitle = focusedItem->subtitle.empty() ? "Port · PortMaster" : "Port · " + focusedItem->subtitle;
                    break;
                case ItemKind::EmulatorSystem:
                    subtitle = "Emulador";
                    break;
                case ItemKind::UserFolder:
                    subtitle = "Carpeta";
                    break;
                case ItemKind::StoreApp:
                    subtitle = "Tienda de aplicaciones";
                    break;
                case ItemKind::CustomWidget:
                    subtitle = focusedItem->subtitle.empty() ? "Widget" : "Widget · " + focusedItem->subtitle;
                    break;
                case ItemKind::SystemApp:
                    subtitle = focusedItem->subtitle.empty() ? "Aplicación" : "Aplicación · " + focusedItem->subtitle;
                    break;
                default:
                    subtitle = focusedItem->subtitle;
                    break;
            }
        }

        std::string title = focusedItem->title;
        int textWidth = 0, textHeight = 0;
        if (fontMd && TTF_SizeUTF8(fontMd, title.c_str(), &textWidth, &textHeight) == 0) {
            while (textWidth > plateW - 36 && title.size() > 4) {
                size_t cut = title.size() - 1;
                while (cut > 0 && (static_cast<unsigned char>(title[cut]) & 0xC0) == 0x80) --cut;
                title.resize(cut);
                if (TTF_SizeUTF8(fontMd, (title + "...").c_str(), &textWidth, &textHeight) != 0) break;
            }
            if (title != focusedItem->title) title += "...";
        }
        drawText(r, fontMd, title, plateX + 18, plateY + 20, th.textPrimary, false, true, alpha);
        if (!subtitle.empty())
            drawText(r, fontSm, subtitle, plateX + 18, plateY + 42, th.textMuted, false, true, alpha);
    }

    void render(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm,
                const ThemeColors& th, const std::vector<AppItem>& allItems, const std::string& assetsRoot,
                const std::vector<std::string>& pinnedIds,
                const std::string& suspendedTitle = "",
                const std::vector<std::string>& recentIds = {}) {
        (void)fontLg;
        auto items = filteredItems(allItems, pinnedIds, recentIds);

        // Stitch deck composition: compact section tabs, a recent-games shelf,
        // a clear selected-item detail panel, and a small app launcher row.
        const char* tabs[] = {"Juegos", "Emuladores"};
        int tx = 28;
        for (int t = 0; t < 2; ++t) {
            const int w = t == 0 ? 82 : 116;
            const bool active = static_cast<int>(filter) == t;
            MadoraDesignEngine::drawChip(r, tx, 62, w, 27, active, th);
            drawText(r, fontSm, tabs[t], tx + w / 2, 75,
                     active ? th.textPrimary : th.textMuted, true, true);
            tx += w + 8;
        }
        drawText(r, fontMd, filter == HomeFilter::Home ? "Juegos recientes" : "Emuladores", 28, 111, th.textPrimary, false, true);
        if (editMode) drawTextRight(r, fontSm, "A Mover   ·   B Terminar", 610, 111, th.focusBorder);

        const int cardW = 104, cardH = 112, gap = 12, startX = 28, cardY = 128;
        const int visible = std::min(5, static_cast<int>(items.size()));
        int first = std::max(0, std::min(selectedIdx - 2, static_cast<int>(items.size()) - visible));
        for (int slot = 0; slot < visible; ++slot) {
            const int i = first + slot;
            const int baseX = startX + slot * (cardW + gap);
            const bool focused = dockIdx == -1 && !profileFocus && i == selectedIdx;
            const float scale = i < 128 ? cardScales[i].current : 1.0f;
            const int w = static_cast<int>(cardW * scale), h = static_cast<int>(cardH * scale);
            const int x = baseX - (w - cardW) / 2;
            const int y = cardY + (i < 128 ? static_cast<int>(cardLifts[i].current) : 0) - (h - cardH) / 2;
            MadoraDesignEngine::drawPanel(r, x, y, w, h, 14, focused || (editMode && grabIdx == i), th);
            const std::string& imagePath = !items[i].coverPath.empty() ? items[i].coverPath : items[i].iconPath;
            SDL_Texture* art = imagePath.empty() ? nullptr : texCache.getRounded(r, imagePath, 0.12f);
            if (art) {
                SDL_Rect dst{x + 5, y + 5, w - 10, h - 10};
                SDL_RenderCopy(r, art, nullptr, &dst);
            } else {
                drawText(r, fontSm, items[i].title, x + w / 2, y + h / 2,
                         th.textPrimary, true, true);
            }
            if (focused) fillRoundedRect(r, x + 5, y + h - 5, w - 10, 3, 2, th.focusBorder, 1.0f);
        }
        if (items.empty()) {
            MadoraDesignEngine::drawPanel(r, 28, cardY, 568, cardH, 14, false, th);
            const char* emptyLabel = libraryFilterIdx == 1 ? "Los juegos que abras aparecerán aquí" : "No hay aplicaciones fijadas en esta sección";
            drawText(r, fontSm, emptyLabel, 312, cardY + cardH / 2, th.textMuted, true, true);
        }

        if (!items.empty() && selectedIdx >= 0 && selectedIdx < static_cast<int>(items.size())) {
            const auto& item = items[selectedIdx];
            const float detailOpen = easeOutCubic(detailSlideProgress);
            const float detailAlpha = 0.78f + detailOpen * 0.22f;
            const int detailX = 28 + static_cast<int>((1.0f - detailOpen) * detailSlideDirection * 14.0f);
            MadoraDesignEngine::drawPanel(r, detailX, 236, 584, 88, 14, false, th, detailAlpha);
            drawText(r, fontMd, item.title, detailX + 18, 258, th.textPrimary, false, true, detailAlpha);
            std::string type = item.kind == ItemKind::PortGame ? "Port · PortMaster" :
                               item.kind == ItemKind::EmulatorSystem ? "Emulador" :
                               item.kind == ItemKind::RomGame ? "Juego" : item.subtitle;
            drawText(r, fontSm, type, detailX + 18, 280, th.textMuted, false, true, detailAlpha);
            const bool thisItemSuspended = !suspendedTitle.empty() && suspendedTitle == item.title;
            drawText(r, fontSm, thisItemSuspended ? "Partida suspendida · Continuar" : "Listo para jugar",
                     detailX + 18, 302, th.focusBorder, false, true, detailAlpha);
            MadoraDesignEngine::drawButton(r, detailX + 452, 258, 112, 42, true, th, detailAlpha);
            drawText(r, fontSm, thisItemSuspended ? "A  Continuar" : "A  Abrir", detailX + 508, 279, th.textPrimary, true, true, detailAlpha);
        }

        if (filter == HomeFilter::Home) {
            MadoraDesignEngine::drawChip(r, 28, 337, 150, 30, libraryFilterIdx == 0, th, 1.0f, filterFocus == 0);
            drawText(r, fontSm, "Toda la librería", 103, 352, libraryFilterIdx == 0 || filterFocus == 0 ? th.textPrimary : th.textMuted, true, true);
            MadoraDesignEngine::drawChip(r, 188, 337, 132, 30, libraryFilterIdx == 1, th, 1.0f, filterFocus == 1);
            drawText(r, fontSm, "Volver a jugar", 254, 352, libraryFilterIdx == 1 || filterFocus == 1 ? th.textPrimary : th.textMuted, true, true);
            MadoraDesignEngine::drawChip(r, 330, 337, 76, 30, libraryFilterIdx == 2, th, 1.0f, filterFocus == 2);
            drawText(r, fontSm, "Apps", 368, 352, libraryFilterIdx == 2 || filterFocus == 2 ? th.textPrimary : th.textMuted, true, true);
        } else {
            drawText(r, fontSm, "SISTEMAS DISPONIBLES", 28, 352, th.textMuted, false, true);
        }
        drawText(r, fontSm, "De tu biblioteca", 28, 380, th.textMuted, false, true);
        const std::string dockIcons[5] = {assetsRoot + "/icons/glyph_home.png", assetsRoot + "/icons/glyph_store.png",
            assetsRoot + "/icons/glyph_media.png", assetsRoot + "/icons/glyph_files.png", assetsRoot + "/icons/glyph_settings.png"};
        const char* labels[5] = {"Inicio", "Tienda", "Multimedia", "Archivos", "Ajustes"};
        for (int d = 0; d < 5; ++d) {
            const int x = 30 + d * 119;
            MadoraDesignEngine::drawPanel(r, x - 5, 389, 108, 56, 12, dockIdx == d, th);
            SDL_Texture* itex = texCache.get(r, dockIcons[d]);
            if (itex) { SDL_Rect dst{x + 3, 398, 24, 24}; SDL_RenderCopy(r, itex, nullptr, &dst); }
            drawText(r, fontSm, labels[d], x + 34, 411, dockIdx == d ? th.textPrimary : th.textMuted, false, true);
        }

        int ex = 494, ey = 62, ew = 128, eh = 27;
        bool eFocus = (dockIdx == 5 || editMode);
        if (eFocus) fillRoundedRect(r, ex, ey, ew, eh, 13, th.focusBorder, 0.20f);
        drawText(r, fontSm, editMode ? "A  Guardar orden" : "Editar inicio", ex + ew / 2, ey + eh / 2,
                 eFocus ? th.textPrimary : th.textMuted, true, true);
        drawText(r, fontSm, "A  Abrir     FN + X  Buscar     SELECT / B  Ajustes", 320, 466, th.textMuted, true, true);
    }
};

} // namespace madora
