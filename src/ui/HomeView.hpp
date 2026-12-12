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
#include <cctype>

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
    std::string searchQuery;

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
    int carouselFromIndex = -1;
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
            if (!searchQuery.empty()) {
                auto lower = [](std::string value) {
                    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                    return value;
                };
                const std::string query = lower(searchQuery);
                if (lower(item.title).find(query) == std::string::npos && lower(item.subtitle).find(query) == std::string::npos) continue;
                out.push_back(item);
                continue;
            }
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
                carouselFromIndex = detailPreviousIndex;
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
        detailSlideProgress = std::min(1.0f, detailSlideProgress + dt * 5.5f);
        bgSlideProgress = std::min(1.0f, bgSlideProgress + dt * 5.5f);

        for (int i = 0; i < 128 && i < itemCount; ++i) {
            cardScales[i].target = 1.0f;
            cardLifts[i].target = 0.0f;
            cardScales[i].update(dt);
            cardLifts[i].update(dt);
        }

        // Dynamic background crossfade when focused card changes
        std::string nextBg;
        if (selectedIdx >= 0 && selectedIdx < (int)visibleItems.size()) {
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
        fillRoundedRect(r, 0, 452, 640, 28, 0, th.bgTop, 0.90f);
        fillRoundedRect(r, 0, 452, 640, 1, 0, th.cardBorder, 0.32f);
        fillRoundedRect(r, 10, 455, 74, 20, 10, th.textPrimary, 1.0f);
        drawText(r, fontSm, "MADORA", 47, 465, th.bgTop, true, true);
        drawText(r, fontSm, "Menú", 91, 465, th.textMuted, false, true);
        fillRoundedRect(r, 265, 455, 18, 18, 9, th.focusBorder, 1.0f);
        drawText(r, fontSm, "A", 274, 464, {255,255,255,255}, true, true);
        drawText(r, fontSm, "Iniciar", 290, 465, th.textMuted, false, true);
        fillRoundedRect(r, 364, 455, 26, 18, 9, th.cardBg, 1.0f);
        drawText(r, fontSm, "+", 377, 464, th.textPrimary, true, true);
        drawText(r, fontSm, "Opciones", 397, 465, th.textMuted, false, true);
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
        (void)assetsRoot; (void)fontLg;
        drawText(r, fontMd, clockStr, 18, 21, th.textPrimary, true, true, alphaMul);
        drawText(r, fontSm, "Madora", 90, 21, th.textMuted, false, true, alphaMul);
        drawMaterialIcon(r, iconFont, "brightness_6", 482, 20, th.textMuted, alphaMul, 16);
        if (notificationCount > 0)
            drawMaterialIcon(r, iconFont, "notifications", 510, 20, th.focusBorder, alphaMul, 16);
        drawMaterialIcon(r, iconFont, "wifi", 536, 20, wifiOn ? th.textPrimary : th.textMuted, alphaMul, 16);
        drawMaterialIcon(r, iconFont, "battery_full", 560, 20, th.focusBorder, alphaMul, 16);
        drawText(r, fontSm, std::to_string(std::max(0, std::min(100, batteryPct))) + "%", 582, 20, th.textPrimary, false, true, alphaMul);
        const int headerProfileX = 626;
        MadoraDesignEngine::drawPanel(r, headerProfileX - 11, 7, 22, 22, 11, profileFocus == 1, th, alphaMul);
        SDL_Texture* avatar = avatarPath.empty() ? nullptr : texCache.getRounded(r, avatarPath, 0.49f);
        if (avatar) {
            SDL_SetTextureAlphaMod(avatar, static_cast<Uint8>(255 * alphaMul));
            SDL_Rect avatarRect{headerProfileX - 9, 9, 18, 18};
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
                const std::vector<std::string>& recentIds = {},
                const std::string& activeAvatarPath = "") {
        auto items = filteredItems(allItems, pinnedIds, recentIds);
        (void)fontLg; (void)assetsRoot;
        if (!searchQuery.empty()) drawText(r, fontSm, "RESULTADOS DE BÚSQUEDA", 12, 62, th.textMuted, true, true);
        else if (filter == HomeFilter::Home) drawText(r, fontSm, "JUEGOS RECIENTES", 12, 62, th.textMuted, true, true);
        else drawText(r, fontSm, "EMULADORES", 12, 62, th.textMuted, true, true);
        if (editMode) drawTextRight(r, fontSm, "A Mover   ·   B Terminar", 612, 62, th.focusBorder);
        const int listX = 8, listY = 151, cardH = 150, miniW = 92, gap = 8, featuredW = 300;
        const int first = std::max(0, std::min(selectedIdx, static_cast<int>(items.size()) - 1));
        const bool transitioning = carouselFromIndex >= 0 && carouselFromIndex != first && detailSlideProgress < 1.0f;
        const float motion = transitioning ? easeOutCubic(detailSlideProgress) : 1.0f;
        const int direction = detailSlideDirection >= 0.0f ? 1 : -1;
        if (items.empty()) {
            MadoraDesignEngine::drawPanel(r, listX, listY, 380, cardH, 18, false, th);
            drawText(r, fontSm, "Tu biblioteca aparecerá aquí", listX + 190, listY + cardH / 2, th.textMuted, true, true);
        }
        const int startSlot = transitioning && direction < 0 ? -1 : 0;
        const int endSlot = transitioning ? (direction > 0 ? 4 : 3) : std::min(3, static_cast<int>(items.size()) - 1);
        const int slotCount = std::max(0, endSlot - startSlot + 1);
        for (int order = 0; order < slotCount && !items.empty(); ++order) {
            const int oldSlot = transitioning && direction < 0 ? endSlot - order : startSlot + order;
            const int idx = (transitioning ? carouselFromIndex + oldSlot : first + oldSlot + startSlot) % static_cast<int>(items.size());
            const int itemIndex = (idx + static_cast<int>(items.size())) % static_cast<int>(items.size());
            const int newSlot = oldSlot - direction;
            auto slotX = [&](int slot) {
                if (slot == 0) return listX;
                if (slot < 0) return listX + slot * (miniW + gap);
                return listX + featuredW + gap + (slot - 1) * (miniW + gap);
            };
            const int fromX = slotX(oldSlot);
            const int toX = transitioning ? slotX(newSlot) : fromX;
            const float xF = fromX + (toX - fromX) * motion;
            const int x = static_cast<int>(xF);
            const float fromW = oldSlot == 0 ? static_cast<float>(featuredW) : static_cast<float>(miniW);
            const float toW = transitioning && newSlot == 0 ? static_cast<float>(featuredW) :
                              (transitioning ? static_cast<float>(miniW) : fromW);
            const int cardW = static_cast<int>(fromW + (toW - fromW) * motion);
            const AppItem& item = items[itemIndex];
            const bool featured = transitioning ? newSlot == 0 : oldSlot == 0;
            const bool oldFeatured = transitioning && oldSlot == 0;
            const bool isSuspended = !suspendedTitle.empty() && suspendedTitle == item.title;
            MadoraDesignEngine::drawPanel(r, x, listY, std::max(1, cardW), cardH, 18, featured && !transitioning, th);
            SDL_Texture* art = item.coverPath.empty() ? nullptr : texCache.getRounded(r, item.coverPath, 0.12f);
            if (art) {
                SDL_Rect dst{x + 2, listY + 2, std::max(1, cardW - 4), cardH - 4};
                renderTextureFit(r, art, dst);
            } else {
                drawMaterialIcon(r, iconFont, materialIconFor(item), x + std::max(1, cardW) / 2,
                                 listY + cardH / 2, featured ? th.focusBorder : th.textMuted, 1.0f, featured ? 54 : 30);
            }
            if (transitioning && oldFeatured)
                MadoraDesignEngine::drawOutline(r, x, listY, cardW, cardH, 18, th.focusBorder, 0.98f * (1.0f - motion));
            if (transitioning && featured)
                MadoraDesignEngine::drawOutline(r, x, listY, cardW, cardH, 18, th.focusBorder, 0.98f * motion);
            else if (featured)
                MadoraDesignEngine::drawOutline(r, x, listY, cardW, cardH, 18, th.focusBorder, 0.98f);
            if ((featured || oldFeatured) && cardW > 150) {
                const float badgeAlpha = transitioning ? (oldFeatured ? 1.0f - motion : motion) : 1.0f;
                const char* badge = isSuspended ? "Continuar" : "Abrir";
                fillRoundedRect(r, x + 12, listY + 10, isSuspended ? 82 : 56, 22, 11, {16, 20, 29, 238}, badgeAlpha);
                drawText(r, fontSm, badge, x + (isSuspended ? 53 : 40), listY + 21, {255,255,255,255}, true, true, badgeAlpha);
            } else if (!featured && (transitioning ? newSlot : oldSlot) == 1 && cardW > 70) {
                fillRoundedRect(r, x + 6, listY + 6, cardW - 12, 22, 11, th.focusBorder);
                drawText(r, fontSm, "Nuevo", x + cardW / 2, listY + 17, th.textPrimary, true, true);
            }
        }
        if (!items.empty()) {
            const AppItem& item = items[first];
            const bool isSuspended = !suspendedTitle.empty() && suspendedTitle == item.title;
            const float textAlpha = static_cast<float>(motion);
            const int textShift = static_cast<int>((1.0f - motion) * -direction * 12.0f);
            std::string type = item.kind == ItemKind::PortGame ? "Port" :
                item.kind == ItemKind::EmulatorSystem ? "Emulador" :
                item.kind == ItemKind::RomGame ? "Juego" : item.subtitle;
            const std::string systemLine = item.subtitle.empty() ? type : type + " · " + item.subtitle;
            drawText(r, fontSm, systemLine, 14 + textShift, 91, th.focusBorder, true, true, textAlpha);
            drawText(r, fontLg, item.title, 14 + textShift, 120, th.textPrimary, false, true, textAlpha);
            drawText(r, fontSm, isSuspended ? "Suspendido · listo para continuar" :
                     (item.kind == ItemKind::PortGame ? "PortMaster · Listo para jugar" : "Jugado recientemente"),
                     16 + textShift, 137, th.textMuted, false, true, textAlpha);
            fillRoundedRect(r, 550, 103, 78, 34, 17, {26, 183, 102, 255}, textAlpha);
            drawMaterialIcon(r, iconFont, "play_arrow", 568, 120, {10, 34, 20, 255}, textAlpha, 18);
            drawText(r, fontSm, isSuspended ? "Continuar" : "Jugar", 600, 120, {10, 34, 20, 255}, true, true, textAlpha);
        }
        const char* navIcons[] = {"person", "storefront", "photo_library", "sports_esports", "settings"};
        const char* navLabels[] = {"Perfil", "Tienda", "Capturas", "Controles", "Ajustes"};
        const int centers[] = {182, 250, 320, 390, 458};
        for (int i = 0; i < 5; ++i) {
            const bool active = dockIdx == i;
            fillRoundedRect(r, centers[i] - 17, 382, 34, 34, 17, active ? th.focusGlow : th.cardBg, 0.92f);
            if (active) MadoraDesignEngine::drawOutline(r, centers[i] - 17, 382, 34, 34, 17, th.focusBorder, 0.85f);
            if (i == 0 && !activeAvatarPath.empty()) {
                SDL_Texture* profile = texCache.getRounded(r, activeAvatarPath, 0.49f);
                if (profile) { SDL_Rect d{centers[i] - 14, 385, 28, 28}; SDL_RenderCopy(r, profile, nullptr, &d); }
                else drawMaterialIcon(r, iconFont, navIcons[i], centers[i], 399, active ? th.textPrimary : th.textMuted, 1.0f, 21);
            } else drawMaterialIcon(r, iconFont, navIcons[i], centers[i], 399, active ? th.textPrimary : th.textMuted, 1.0f, 21);
            if (active) drawText(r, fontSm, navLabels[i], centers[i], 426, th.textPrimary, true, true);
        }
        renderBottomBar(r, fontSm, th);
    }
};

} // namespace madora
