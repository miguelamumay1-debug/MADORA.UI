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
                const bool pinned = std::find(pinnedIds.begin(), pinnedIds.end(), item.id) != pinnedIds.end() &&
                                    item.kind != ItemKind::EmulatorSystem;
                const bool recent = std::find(recentIds.begin(), recentIds.end(), item.id) != recentIds.end() &&
                                    (item.kind == ItemKind::RomGame || item.kind == ItemKind::PortGame);
                const bool app = item.kind == ItemKind::SystemApp || item.kind == ItemKind::StoreApp ||
                                 item.kind == ItemKind::PortsHub || item.kind == ItemKind::CustomWidget || item.kind == ItemKind::UserFolder;
                if ((libraryFilterIdx == 0 && (pinned || recent)) || (libraryFilterIdx == 1 && recent) ||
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
            cardScales[i].target = 1.0f;
            cardLifts[i].target = 0.0f;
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

    void ensureDrawerVisible(int index, int itemCount, int columns = 1) {
        const int rowHeight = 50;
        const int viewportHeight = 322;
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

    static const char* materialIconFor(const AppItem& item) {
        if (item.id == "apps_drawer") return "apps";
        if (item.id == "drawer_home") return "home";
        if (item.id == "drawer_store") return "storefront";
        if (item.id == "drawer_music" || item.id == "drawer_gallery") return "perm_media";
        if (item.id == "drawer_files") return "folder";
        if (item.id == "drawer_settings") return "settings";
        if (item.kind == ItemKind::EmulatorSystem) return "sports_esports";
        if (item.kind == ItemKind::PortsHub || item.kind == ItemKind::PortGame) return "videogame_asset";
        if (item.kind == ItemKind::UserFolder) return "folder";
        return "apps";
    }

    static void renderTextureFit(SDL_Renderer* r, SDL_Texture* texture, const SDL_Rect& area) {
        if (!texture || area.w <= 0 || area.h <= 0) return;
        int sourceW = 0, sourceH = 0;
        SDL_QueryTexture(texture, nullptr, nullptr, &sourceW, &sourceH);
        if (sourceW <= 0 || sourceH <= 0) return;
        const float scale = std::min(area.w / static_cast<float>(sourceW), area.h / static_cast<float>(sourceH));
        const int w = std::max(1, static_cast<int>(sourceW * scale));
        const int h = std::max(1, static_cast<int>(sourceH * scale));
        SDL_Rect dst{area.x + (area.w - w) / 2, area.y + (area.h - h) / 2, w, h};
        SDL_RenderCopy(r, texture, nullptr, &dst);
    }

    void renderBottomBar(SDL_Renderer* r, TTF_Font* fontSm, const ThemeColors& th) {
        fillRoundedRect(r, 0, 448, 640, 32, 0, th.bgTop, 0.98f);
        fillRoundedRect(r, 0, 448, 640, 1, 0, th.cardBorder, 0.55f);
        fillRoundedRect(r, 10, 454, 82, 22, 11, th.textPrimary, 1.0f);
        drawText(r, fontSm, "MADORA", 51, 465, th.bgTop, true, true);
        drawText(r, fontSm, "Menú", 100, 465, th.textMuted, false, true);
        drawText(r, fontSm, "FN + X", 332, 465, th.textPrimary, true, true);
        drawText(r, fontSm, "Buscar", 359, 465, th.textMuted, false, true);
        drawText(r, fontSm, "SELECT / B", 432, 465, th.textPrimary, true, true);
        drawText(r, fontSm, "Ajustes", 493, 465, th.textMuted, false, true);
        fillRoundedRect(r, 548, 454, 20, 20, 10, th.focusBorder, 1.0f);
        drawText(r, fontSm, "A", 558, 464, {255,255,255,255}, true, true);
        drawText(r, fontSm, "Seleccionar", 575, 465, th.textMuted, false, true);
    }

    void renderLibraryGrid(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontTitle, TTF_Font* fontUi, TTF_Font* iconFont,
                           const ThemeColors& th, const std::vector<AppItem>& items, int selected,
                           const std::string& assetsRoot, float alpha = 1.0f) {
        drawText(r, fontTitle, "Biblioteca", 24, 73, th.textPrimary, false, true, alpha);
        drawTextRight(r, fontUi, "A Abrir   ·   Y Fijar en Inicio   ·   B Volver", 614, 73, th.textMuted, alpha);
        const int rowHeight = 50, startY = 104, viewportHeight = 326;
        const float maxScroll = std::max(0.0f, static_cast<float>(static_cast<int>(items.size()) * rowHeight - viewportHeight));
        SDL_Rect clip{0, startY - 2, 640, viewportHeight + 4};
        SDL_RenderSetClipRect(r, &clip);
        const int first = std::max(0, static_cast<int>(drawerScrollY.current / rowHeight) - 1);
        const int last = std::min(static_cast<int>(items.size()), first + viewportHeight / rowHeight + 3);
        for (int i = first; i < last; ++i) {
            const int x = 20, y = startY + i * rowHeight - static_cast<int>(drawerScrollY.current);
            const bool focused = i == selected;
            MadoraDesignEngine::drawListRow(r, x, y, 600, rowHeight, focused, th, alpha);
            SDL_Texture* cover = !items[i].coverPath.empty() ? texCache.getRounded(r, items[i].coverPath, 0.18f) : nullptr;
            if (cover) {
                SDL_SetTextureAlphaMod(cover, static_cast<Uint8>(255 * alpha));
                SDL_Rect dst{x + 7, y + 5, 38, 38}; SDL_RenderCopy(r, cover, nullptr, &dst);
            } else {
                drawMaterialIcon(r, iconFont, materialIconFor(items[i]), x + 26, y + 25,
                                 focused ? th.focusBorder : th.textMuted, alpha);
            }
            drawText(r, fontUi, items[i].title, x + 60, y + 15, focused ? th.textPrimary : th.textMuted, false, true, alpha);
            drawTextRight(r, fontUi, items[i].subtitle.empty() ? "Madora" : items[i].subtitle, x + 590, y + 15, th.textMuted, alpha);
        }
        SDL_RenderSetClipRect(r, nullptr);
        if (maxScroll > 0.0f) {
            const int trackY = startY + 4, trackH = viewportHeight - 8;
            fillRoundedRect(r, 628, trackY, 3, trackH, 2, th.cardBorder, alpha * 0.55f);
            const int thumbH = std::max(28, static_cast<int>(trackH * viewportHeight / (items.size() * rowHeight)));
            const int thumbY = trackY + static_cast<int>((trackH - thumbH) * (drawerScrollY.current / maxScroll));
            fillRoundedRect(r, 628, thumbY, 3, thumbH, 2, th.focusBorder, alpha * 0.9f);
        }
        renderBottomBar(r, fontUi, th);
        (void)assetsRoot;
    }

    void renderTopBar(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm, TTF_Font* iconFont,
                      const ThemeColors& th, const std::string& assetsRoot,
                      const std::string& activeUser, const std::string& clockStr,
                      int batteryPct, bool wifiOn, const std::string& avatarPath = "", float alphaMul = 1.0f,
                      int notificationCount = 0) {
        (void)assetsRoot; (void)fontLg; (void)batteryPct;
        fillRoundedRect(r, 0, 0, 640, 38, 0, th.bgTop, alphaMul);
        drawMaterialIcon(r, iconFont, "search", 10, 19, th.textMuted, alphaMul, 16);
        drawText(r, fontSm, "Buscar juegos, géneros o perfiles...", 24, 19, th.textMuted, false, true, alphaMul);
        drawMaterialIcon(r, iconFont, "settings", 360, 19, th.textMuted, alphaMul, 16);
        drawMaterialIcon(r, iconFont, "notifications", 396, 19, notificationCount > 0 ? th.focusBorder : th.textMuted, alphaMul, 16);
        drawMaterialIcon(r, iconFont, "wifi", 432, 19, wifiOn ? th.textPrimary : th.textMuted, alphaMul, 16);
        drawMaterialIcon(r, iconFont, "battery_full", 456, 19, th.textPrimary, alphaMul, 16);
        drawText(r, fontSm, clockStr, 488, 19, th.textPrimary, false, true, alphaMul);
        fillRoundedRect(r, 0, 37, 640, 1, 0, th.cardBorder, alphaMul * 0.55f);
        const int headerProfileX = 610;
        MadoraDesignEngine::drawPanel(r, headerProfileX - 13, 5, 26, 26, 13, profileFocus == 1, th, alphaMul);
        SDL_Texture* avatar = avatarPath.empty() ? nullptr : texCache.getRounded(r, avatarPath, 0.49f);
        if (avatar) {
            SDL_SetTextureAlphaMod(avatar, static_cast<Uint8>(255 * alphaMul));
            SDL_Rect avatarRect{headerProfileX - 10, 8, 20, 20};
            SDL_RenderCopy(r, avatar, nullptr, &avatarRect);
        } else {
            std::string init = activeUser.empty() ? "m" : activeUser.substr(0, 1);
            drawText(r, fontMd, init, headerProfileX, 18, th.textPrimary, true, true, alphaMul);
        }
    }

    // Horizontal single-row 60 FPS carousel (matching 8.png & 9.png)
    void renderHorizontalCarousel(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontTitle, TTF_Font* fontMd, TTF_Font* fontSm, TTF_Font* iconFont,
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
            const std::string& imgPath = items[i].coverPath;
            const bool hasArtwork = !items[i].coverPath.empty();
            MadoraDesignEngine::drawPanel(r, cx, cy, cw, ch, 14, focused || grabbed, th);
            SDL_Texture* tex = texCache.getRounded(r, imgPath, 0.18f);
            if (tex) {
                SDL_SetTextureAlphaMod(tex, 255);
                if (hasArtwork || items[i].kind == ItemKind::CustomWidget) {
                    SDL_Rect dst{cx + 8, cy + 8, cw - 16, ch - 16};
                    renderTextureFit(r, tex, dst);
                } else {
                    int iconSz = (cw * 82) / 100;
                    SDL_Rect dst{cx + (cw - iconSz) / 2, cy + (ch - iconSz) / 2, iconSz, iconSz};
                    SDL_RenderCopy(r, tex, nullptr, &dst);
                }
            } else {
                drawMaterialIcon(r, iconFont, materialIconFor(items[i]), cx + cw / 2, cy + ch / 2, th.textMuted);
            }

        }

        if (!focusedItem) return;

        const float open = easeOutCubic(detailSlideProgress);
        const float alpha = 0.98f * open;
        const int plateW = 420;
        const int plateX = std::max(10, std::min(640 - plateW - 10, focusedCenterX - plateW / 2));
        const int plateY = focusedTop + focusedSize + 24;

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
        drawText(r, fontMd, title, plateX + 2, plateY, th.textPrimary, false, true, alpha);
        if (!subtitle.empty())
            drawText(r, fontSm, subtitle, plateX + 2, plateY + 22, th.textMuted, false, true, alpha);
    }

    void render(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm, TTF_Font* iconFont,
                const ThemeColors& th, const std::vector<AppItem>& allItems, const std::string& assetsRoot,
                const std::vector<std::string>& pinnedIds,
                const std::string& suspendedTitle = "",
                const std::vector<std::string>& recentIds = {}) {
        auto items = filteredItems(allItems, pinnedIds, recentIds);
        (void)fontLg; (void)assetsRoot;
        if (filter == HomeFilter::Home) drawText(r, fontMd, "Juegos recientes", 8, 60, th.textPrimary, false, true);
        else drawText(r, fontMd, "Emuladores", 8, 60, th.textPrimary, false, true);
        if (editMode) drawTextRight(r, fontSm, "A Mover   ·   B Terminar", 612, 60, th.focusBorder);
        const int cardX = 8, cardY = 78;
        if (!items.empty() && selectedIdx >= 0 && selectedIdx < static_cast<int>(items.size())) {
            const AppItem& item = items[selectedIdx];
            const float open = easeOutCubic(detailSlideProgress);
            const int cardW = 322, cardH = 142;
            const std::string& artPath = item.coverPath;
            SDL_Texture* art = artPath.empty() ? nullptr : texCache.getRounded(r, artPath, 0.10f);
            MadoraDesignEngine::drawPanel(r, cardX, cardY, cardW, cardH, 18, false, th);
            fillRoundedRect(r, cardX, cardY, cardW, cardH, 18, th.cardBg, 1.0f);
            if (art) {
                SDL_SetTextureAlphaMod(art, 255);
                SDL_Rect area{cardX, cardY, cardW, cardH}; renderTextureFit(r, art, area);
                fillRoundedRect(r, cardX + 2, cardY + 2, cardW - 4, cardH - 4, 16, {12, 16, 24, 255}, 0.08f);
            } else {
                MadoraDesignEngine::drawPanel(r, cardX, cardY, cardW, cardH, 16, false, th);
                drawMaterialIcon(r, iconFont, materialIconFor(item), cardX + cardW / 2, cardY + cardH / 2,
                                 th.focusBorder, open);
            }
            MadoraDesignEngine::drawOutline(r, cardX, cardY, cardW, cardH, 18, th.focusBorder, open * 0.96f);
            const bool thisItemSuspended = !suspendedTitle.empty() && suspendedTitle == item.title;
            if (thisItemSuspended && open > 0.45f) {
                fillRoundedRect(r, 18, 87, 82, 21, 11, {18, 22, 30, 235}, open);
                drawText(r, fontSm, "Continuar", 59, 97, {255,255,255,255}, true, true, open);
            }
            MadoraDesignEngine::drawOutline(r, cardX, cardY, cardW, cardH, 18, th.focusBorder, 0.96f);
            for (int k = 1; k <= 3; ++k) {
                const int x = 344, y = 78 + (k - 1) * 48;
                const int idx = items.empty() ? 0 : (selectedIdx + k) % static_cast<int>(items.size());
                const std::string& nextPath = items.empty() ? item.coverPath : items[idx].coverPath;
                SDL_Texture* next = nextPath.empty() ? nullptr : texCache.getRounded(r, nextPath, 0.16f);
                MadoraDesignEngine::drawPanel(r, x, y, 88, 42, 12, false, th);
                if (next) { SDL_Rect d{x, y, 88, 42}; renderTextureFit(r, next, d); }
                else drawMaterialIcon(r, iconFont, items.empty() ? "videogame_asset" : materialIconFor(items[idx]), x + 44, y + 21, th.textMuted, 1.0f, 26);
                if (k == 1) {
                    fillRoundedRect(r, x + 3, y + 3, 38, 15, 8, {20, 24, 35, 230});
                    drawText(r, fontSm, "Nuevo", x + 22, y + 10, {255,255,255,255}, true, true);
                }
            }
            const int slide = static_cast<int>((1.0f - open) * detailSlideDirection * 12.0f);
            fillRoundedRect(r, 8, 237, 30, 30, 15, {38, 196, 112, 255});
            drawMaterialIcon(r, iconFont, "play_arrow", 23, 252, {12, 26, 19, 255}, open, 19);
            std::string type = item.kind == ItemKind::PortGame ? "Port" : item.kind == ItemKind::EmulatorSystem ? "Emulador" :
                               item.kind == ItemKind::RomGame ? "Juego" : item.subtitle;
            drawText(r, fontMd, item.title, 48 + slide, 244, th.textPrimary, false, true, open);
            fillRoundedRect(r, 48 + slide, 256, 68, 19, 9, th.focusGlow, open);
            drawText(r, fontSm, type, 82 + slide, 265, th.textPrimary, true, true, open);
            drawText(r, fontSm, item.kind == ItemKind::PortGame ? "PortMaster · Listo para jugar" :
                     (thisItemSuspended ? "Partida suspendida · Continuar" : "Listo para jugar"),
                     48 + slide, 285, th.textMuted, false, true, open);
        } else {
            MadoraDesignEngine::drawPanel(r, cardX, cardY, 322, 142, 18, false, th);
            drawText(r, fontSm, "Tus juegos aparecerán aquí", cardX + 161, cardY + 71, th.textMuted, true, true);
        }
        const char* tabLabels[] = {"Toda la librería 24", "Volver a jugar", "Apps"};
        const int tabWidths[] = {172, 142, 76};
        int tabX = (640 - (172 + 142 + 76 + 16)) / 2;
        for (int i = 0; i < 3; ++i) {
            const bool active = libraryFilterIdx == i;
            MadoraDesignEngine::drawChip(r, tabX, 320, tabWidths[i], 27, active, th, 1.0f, filterFocus == i);
            drawText(r, fontSm, tabLabels[i], tabX + tabWidths[i] / 2, 333,
                     active ? th.textPrimary : th.textMuted, true, true);
            tabX += tabWidths[i] + 8;
        }
        drawText(r, fontSm, "De tu biblioteca", 8, 366, th.textPrimary, false, true);
        const int tileCount = std::min(4, static_cast<int>(allItems.size()));
        for (int i = 0; i < tileCount; ++i) {
            const int x = 8 + i * 156;
            MadoraDesignEngine::drawPanel(r, x, 379, 148, 60, 16, false, th);
            const auto& entry = allItems[i];
            SDL_Texture* thumb = entry.coverPath.empty() ? nullptr : texCache.getRounded(r, entry.coverPath, 0.15f);
            if (thumb) { SDL_Rect d{x + 7, 386, 46, 46}; renderTextureFit(r, thumb, d); }
            else drawMaterialIcon(r, iconFont, materialIconFor(entry), x + 30, 409, th.focusBorder, 1.0f, 24);
            drawText(r, fontSm, entry.title, x + 60, 397, th.textPrimary, false, true);
            drawText(r, fontSm, entry.subtitle.empty() ? "Biblioteca" : entry.subtitle, x + 60, 418, th.textMuted, false, true);
        }
        renderBottomBar(r, fontSm, th);
    }
};

} // namespace madora
