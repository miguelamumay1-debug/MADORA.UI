#pragma once
#include "DrawUtils.hpp"
#include "Animations.hpp"
#include "MotionSpec.hpp"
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
    bool scraperRunning = false;
    int scraperProgressPercent = 0;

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
    float detailSlideVelocity = 0.0f;
    float detailSlideAccumulator = 0.0f;
    int detailSlideSteps = 1;
    int carouselFromIndex = -1;
    AnimValue cardScales[128];
    AnimValue cardLifts[128];
    float dockExpansion[5]{};
    float dockExpansionVelocity[5]{};
    float dockSpringAccumulator = 0.0f;
    float cardExpansion[128]{};
    float cardExpansionVelocity[128]{};
    float cardSpringAccumulator = 0.0f;
    float carouselMotionTime = 0.0f;

    static SDL_Color emulatorCardColor(const std::string& id) {
        int rgb = 0x272a32;
        if (id == "snes") rgb = motion::Color_snes;
        else if (id == "gba") rgb = motion::Color_gba;
        else if (id == "nds") rgb = motion::Color_nds;
        else if (id == "psx" || id == "ps1") rgb = motion::Color_ps1;
        else if (id == "psp") rgb = motion::Color_psp;
        else if (id == "n64") rgb = motion::Color_n64;
        return {static_cast<Uint8>((rgb >> 16) & 255), static_cast<Uint8>((rgb >> 8) & 255),
                static_cast<Uint8>(rgb & 255), 255};
    }

    void initAnims() {
        scrollX.snap(0.0f);
        scrollX.speed = 38.0f;
        drawerScrollY.snap(0.0f);
        drawerScrollY.speed = 38.0f;
        bgFade.snap(0.0f);
        bgFade.speed = 40.0f;
        oldBgFade.snap(0.0f);
        oldBgFade.speed = 40.0f;
        for (int i = 0; i < 128; ++i) {
            cardScales[i].snap(1.0f);
            cardScales[i].speed = 36.0f;
            cardLifts[i].snap(0.0f);
            cardLifts[i].speed = 34.0f;
        }
        for (int i = 0; i < 5; ++i) {
            dockExpansion[i] = 0.0f;
            dockExpansionVelocity[i] = 0.0f;
        }
        for (int i = 0; i < 128; ++i) {
            cardExpansion[i] = 0.0f;
            cardExpansionVelocity[i] = 0.0f;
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
                const bool app = item.kind == ItemKind::SystemApp || item.kind == ItemKind::PortsHub ||
                                 item.kind == ItemKind::CustomWidget || item.kind == ItemKind::UserFolder;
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
        int cardSize = (iconSizeMode == 0) ? 112 : ((iconSizeMode == 2) ? 160 : 136);
        int gap = 16;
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
        carouselMotionTime += std::max(0.0f, dt);
        constexpr float dockStep = 1.0f / 240.0f;
        dockSpringAccumulator += std::min(std::max(0.0f, dt), 0.05f);
        while (dockSpringAccumulator >= dockStep) {
            for (int i = 0; i < 5; ++i) {
                const float target = dockIdx == i ? 1.0f : 0.0f;
                const float force = 1180.0f * (target - dockExpansion[i]) - 58.0f * dockExpansionVelocity[i];
                dockExpansionVelocity[i] += force * dockStep;
                dockExpansion[i] += dockExpansionVelocity[i] * dockStep;
            }
            dockSpringAccumulator -= dockStep;
        }
        for (int i = 0; i < 5; ++i) {
            const float target = dockIdx == i ? 1.0f : 0.0f;
            if (std::fabs(target - dockExpansion[i]) < 0.02f && std::fabs(dockExpansionVelocity[i]) < 0.5f) {
                dockExpansion[i] = target;
                dockExpansionVelocity[i] = 0.0f;
            }
        }
        cardSpringAccumulator += std::min(std::max(0.0f, dt), 0.05f);
        while (cardSpringAccumulator >= dockStep) {
            for (int i = 0; i < 128; ++i) {
                const float target = dockIdx == -1 && !profileFocus && i == selectedIdx && i < itemCount ? 1.0f : 0.0f;
                const float force = 1180.0f * (target - cardExpansion[i]) - 58.0f * cardExpansionVelocity[i];
                cardExpansionVelocity[i] += force * dockStep;
                cardExpansion[i] += cardExpansionVelocity[i] * dockStep;
            }
            cardSpringAccumulator -= dockStep;
        }
        for (int i = 0; i < 128; ++i) {
            const float target = dockIdx == -1 && !profileFocus && i == selectedIdx && i < itemCount ? 1.0f : 0.0f;
            if (std::fabs(target - cardExpansion[i]) < 0.02f && std::fabs(cardExpansionVelocity[i]) < 0.5f) {
                cardExpansion[i] = target;
                cardExpansionVelocity[i] = 0.0f;
            }
        }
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
                    detailSlideSteps = std::max(-3, std::min(3, step));
                    if (detailSlideSteps == 0) detailSlideSteps = step >= 0 ? 1 : -1;
                    if (std::abs(step) > 3) carouselFromIndex = -1;
                }
                detailItemId = selectedId;
                detailPreviousIndex = selectedIdx;
                detailSlideProgress = 0.0f;
                detailSlideVelocity = 0.0f;
                detailSlideAccumulator = 0.0f;
            } else {
                detailPreviousIndex = selectedIdx;
            }
        }
        // Fixed-step spring integration keeps the carousel response consistent
        // on 60 Hz displays and avoids frame-rate-dependent easing jumps.
        constexpr float springStep = 1.0f / 240.0f;
        // A firmer, near-critically damped spring settles quickly without the
        // long soft tail that made rapid D-pad navigation feel delayed.
        constexpr float springStiffness = motion::SlideStiffness;
        constexpr float springDamping = motion::SlideDamping;
        detailSlideAccumulator += std::min(std::max(0.0f, dt), 0.05f);
        while (detailSlideAccumulator >= springStep) {
            const float force = springStiffness * (1.0f - detailSlideProgress) - springDamping * detailSlideVelocity;
            detailSlideVelocity += force * springStep;
            detailSlideProgress += detailSlideVelocity * springStep;
            detailSlideAccumulator -= springStep;
        }
        if (std::fabs(1.0f - detailSlideProgress) < 0.02f && std::fabs(detailSlideVelocity) < 0.5f) {
            detailSlideProgress = 1.0f;
            detailSlideVelocity = 0.0f;
            detailSlideAccumulator = 0.0f;
        }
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
        auto drawLayer = [&](const std::string& path, float opacity) {
            if (path.empty() || opacity <= 0.01f) return;
            SDL_Texture* bg = texCache.getBlurred(r, path, 160);
            if (!bg) return;
            SDL_SetTextureAlphaMod(bg, static_cast<Uint8>(std::max(0.0f, std::min(195.0f, opacity * 195.0f))));
            SDL_Rect dst{-24, 0, 688, 480};
            SDL_RenderCopy(r, bg, nullptr, &dst);
            SDL_SetTextureAlphaMod(bg, 255);
        };
        drawLayer(previousBgPath, oldBgFade.current);
        drawLayer(activeBgPath, bgFade.current);
        float veil = std::max(bgFade.current, oldBgFade.current);
        if (veil > 0.01f) fillRoundedRect(r, 0, 0, 640, 480, 0, th.bgTop, 0.16f * veil);
    }

    static const char* materialIconFor(const AppItem& item) {
        if (item.id == "apps_drawer") return "apps";
        if (item.id == "drawer_home") return "home";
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

    void renderBottomBar(SDL_Renderer* r, TTF_Font* fontMd, TTF_Font* fontSm, const ThemeColors& th) {
        const auto bar = Grid640x480::Footer;
        fillRoundedRect(r, 0, bar.y, Grid640x480::Width, bar.h, 0, th.bgTop, 0.98f);
        fillRoundedRect(r, 0, bar.y, Grid640x480::Width, 1, 0, th.cardBorder, 0.42f);
        fillRoundedRect(r, 16, 452, 80, 24, 12, th.textPrimary, 1.0f);
        drawText(r, fontSm, "MADORA", 56, 464, th.bgTop, true, true);
        drawText(r, fontMd, "Menú", 104, 464, th.textMuted, false, true);
        fillRoundedRect(r, 224, 452, 64, 24, 12, th.cardSurface, 1.0f);
        drawText(r, fontSm, "FN + X", 256, 464, th.textPrimary, true, true);
        drawText(r, fontMd, "Buscar", 296, 464, th.textMuted, false, true);
        fillRoundedRect(r, 368, 452, 88, 24, 12, th.cardSurface, 1.0f);
        drawText(r, fontSm, "SELECT / B", 412, 464, th.textPrimary, true, true);
        drawText(r, fontMd, "Ajustes", 464, 464, th.textMuted, false, true);
        fillRoundedRect(r, 536, 452, 24, 24, 12, th.focusBorder, 1.0f);
        drawText(r, fontSm, "A", 548, 464, {255,255,255,255}, true, true);
        drawText(r, fontMd, "Seleccionar", 568, 464, th.textMuted, false, true);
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
        renderBottomBar(r, fontUi, fontUi, th);
        (void)assetsRoot;
    }

    void renderTopBar(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm, TTF_Font* iconFont,
                      const ThemeColors& th, const std::string& assetsRoot,
                      const std::string& activeUser, const std::string& clockStr,
                      int batteryPct, bool wifiOn, const std::string& avatarPath = "", float alphaMul = 1.0f,
                      int notificationCount = 0) {
        (void)assetsRoot; (void)fontLg; (void)texCache; (void)activeUser; (void)avatarPath; (void)notificationCount;
        // Strict 8px Grid Top Bar: y = 16, h = 32, safe margin = 16
        drawText(r, fontMd, clockStr, 16, 32, th.textPrimary, false, true, alphaMul);
        int clockW = 0, clockH = 0;
        if (fontMd) TTF_SizeUTF8(fontMd, clockStr.c_str(), &clockW, &clockH);
        const int pillX = Grid640x480::snap(16 + std::max(48, clockW) + 8);
        MadoraDesignEngine::drawGridPanel(r, pillX, 20, 64, 24, 12, false, th, alphaMul);
        drawText(r, fontSm, "Madora", pillX + 32, 32, th.textMuted, true, true, alphaMul);

        // Discreet Scraper progress pill in Top Bar when active
        if (scraperRunning) {
            drawMaterialIcon(r, iconFont, "image", 416, 32, th.focusBorder, alphaMul, 16);
            fillRoundedRect(r, 432, 28, 40, 8, 4, th.cardBorder, alphaMul);
            const int progressW = 40 * std::max(0, std::min(100, scraperProgressPercent)) / 100;
            if (progressW > 0) fillRoundedRect(r, 432, 28, progressW, 8, 4, th.focusBorder, alphaMul);
        }

        // Right: Theme contrast icon, Wi-Fi, Battery % + green battery icon (all 8px-snapped)
        MadoraDesignEngine::drawGridPanel(r, 488, 16, 32, 32, 16, false, th, alphaMul);
        drawMaterialIcon(r, iconFont, "brightness_6", 504, 32, th.textMuted, alphaMul, 18);
        drawMaterialIcon(r, iconFont, "wifi", 536, 32, wifiOn ? th.textPrimary : th.textMuted, alphaMul, 18);
        drawText(r, fontSm, std::to_string(std::max(0, std::min(100, batteryPct))) + "%", 576, 32, th.textPrimary, true, true, alphaMul);
        drawMaterialIcon(r, iconFont, "battery_full", 608, 32, th.success, alphaMul, 20);
    }

    // Horizontal single-row 60 FPS carousel (matching 8.png & 9.png)
    void renderHorizontalCarousel(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontTitle, TTF_Font* fontMd, TTF_Font* fontSm, TTF_Font* iconFont,
                                  const ThemeColors& th, const std::vector<AppItem>& items, int baseY) {
        const int cardSize = (iconSizeMode == 0) ? 112 : ((iconSizeMode == 2) ? 160 : 136);
        const int gap = 16;
        const int startX = 16;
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
                const float floatOffset = std::sin(carouselMotionTime * 3.2f) * 3.0f;
                cy += static_cast<int>(std::lround(floatOffset));
            }
            if (focused) {
                focusedItem = &items[i];
                focusedCenterX = cx + cw / 2;
                focusedTop = cy;
                focusedSize = ch;
            }
            bool grabbed = (editMode && i == grabIdx);
            const std::string& imgPath = items[i].coverPath;
            const bool hasArtwork = !items[i].coverPath.empty();
            MadoraDesignEngine::drawGridPanel(r, cx, cy, cw, ch, 16, focused || grabbed, th);
            // Match the art mask to the 8 px inset of the 16 px card frame.
            SDL_Texture* tex = texCache.getRounded(r, imgPath, 0.0625f, 160);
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

        const float open = clamp01(detailSlideProgress);
        const float alpha = 0.98f * open;
        const int plateW = 416;
        const int plateX = Grid640x480::snap(std::max(16, std::min(640 - plateW - 16, focusedCenterX - plateW / 2)));
        const int plateY = Grid640x480::snap(focusedTop + focusedSize + 24);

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
        (void)assetsRoot;
        const int first = std::max(0, std::min(selectedIdx, static_cast<int>(items.size()) - 1));
        auto fitText = [](TTF_Font* font, const std::string& source, int maxWidth) {
            if (!font || source.empty()) return source;
            std::string value = source;
            int width = 0, height = 0;
            if (TTF_SizeUTF8(font, value.c_str(), &width, &height) != 0 || width <= maxWidth) return value;
            while (!value.empty()) {
                size_t cut = value.size() - 1;
                while (cut > 0 && (static_cast<unsigned char>(value[cut]) & 0xC0) == 0x80) --cut;
                value.resize(cut);
                const std::string candidate = value + "…";
                if (TTF_SizeUTF8(font, candidate.c_str(), &width, &height) == 0 && width <= maxWidth) return candidate;
            }
            return std::string("…");
        };
        const float slideMotion = detailSlideProgress;
        const float textMotion = clamp01(detailSlideProgress * 2.0f);
        const int direction = detailSlideDirection >= 0.0f ? 1 : -1;

        // 1. Hero info ABOVE the carousel (strict 8px grid: y = 112..168, x = 16..624)
        if (!items.empty()) {
            const AppItem& item = items[first];
            const bool isSuspended = !suspendedTitle.empty() && suspendedTitle == item.title;
            const int textShift = Grid640x480::snap(static_cast<int>((1.0f - textMotion) * -direction * 16.0f));
            const std::string type = item.kind == ItemKind::PortGame ? "Port" :
                item.kind == ItemKind::EmulatorSystem ? "Emulador" :
                item.kind == ItemKind::RomGame ? "Juego" : item.subtitle;
            const std::string systemLine = item.subtitle.empty() ? type : type + " · " + item.subtitle;

            const int pillW = Grid640x480::snap(std::max(88, std::min(192, static_cast<int>(systemLine.size()) * 7 + 24)));
            fillRoundedRect(r, 16 + textShift, 112, pillW, 24, 12, {47, 111, 237, 255}, textMotion);
            drawText(r, fontSm, systemLine, 16 + textShift + pillW / 2, 124, {255, 255, 255, 255}, true, true, textMotion);
            drawText(r, fontSm, isSuspended ? "Suspendido · listo para continuar" :
                     (item.kind == ItemKind::PortGame ? "PortMaster · Listo para jugar" : "Jugado recientemente"),
                     16 + textShift + pillW + 8, 124, th.textMuted, false, true, textMotion);

            drawText(r, fontLg, fitText(fontLg, item.title, 488), 16 + textShift, 152, th.textPrimary, false, true, textMotion);

            fillRoundedRect(r, 528, 128, 96, 32, 16, {22, 163, 74, 255}, textMotion);
            drawMaterialIcon(r, iconFont, "play_arrow", 548, 144, {10, 34, 20, 255}, textMotion, 20);
            drawText(r, fontMd, isSuspended ? "Seguir" : "Jugar", 584, 144, {10, 34, 20, 255}, true, true, textMotion);
        } else {
            const char* emptyHdr = filter == HomeFilter::Emus ? "Emuladores" :
                                   (filter == HomeFilter::Favorites ? "Favoritos" : "Madora");
            drawText(r, fontLg, emptyHdr, 16, 144, th.textPrimary, false, true);
        }
        if (editMode) drawTextRight(r, fontSm, "A mover · B terminar", 624, 56, th.focusBorder);

        // 2. Horizontal carousel (strict 8px grid: active 192x128 at x=128,y=184; neighbors 96x96 at y=200; gap=16)
        const int activeX = motion::ActiveX, listY = motion::CarouselY, activeW = motion::ActiveWidth,
                  activeH = motion::ActiveHeight, miniSz = motion::MiniSize, gap = motion::Gap;
        if (items.empty()) {
            MadoraDesignEngine::drawGridPanel(r, 16, listY, 360, activeH, 16, false, th);
            drawText(r, fontSm, filter == HomeFilter::Favorites ? "Marca juegos con Y para verlos aquí" : "Tu biblioteca aparecerá aquí",
                     196, listY + activeH / 2, th.textMuted, true, true);
        } else {
            const bool transitioning = carouselFromIndex >= 0 && carouselFromIndex != first &&
                (std::fabs(1.0f - detailSlideProgress) >= 0.01f || std::fabs(detailSlideVelocity) >= 0.12f);
            const int visibleCards = std::min(4, static_cast<int>(items.size()));
            const int delta = transitioning ? detailSlideSteps : 0;
            const int startSlot = transitioning ? std::min(-1, delta) : (visibleCards == 4 ? -1 : 0);
            const int endSlot = transitioning ? std::max(3, delta) : startSlot + visibleCards - 1;
            const int slotCount = std::max(0, endSlot - startSlot + 1);
            const SDL_Rect carouselClip{16, listY, 608, activeH};
            SDL_RenderSetClipRect(r, &carouselClip);
            for (int order = 0; order < slotCount; ++order) {
                const int oldSlot = transitioning && direction < 0 ? endSlot - order : startSlot + order;
                const int idx = (transitioning ? carouselFromIndex + oldSlot : first + oldSlot) % static_cast<int>(items.size());
                const int itemIndex = (idx + static_cast<int>(items.size())) % static_cast<int>(items.size());
                const int newSlot = oldSlot - delta;
                auto slotX = [&](int slot) {
                    if (slot == 0) return activeX;
                    if (slot < 0) return activeX + slot * (miniSz + gap);
                    return activeX + activeW + gap + (slot - 1) * (miniSz + gap);
                };
                const int fromX = slotX(oldSlot);
                const int toX = transitioning ? slotX(newSlot) : fromX;
                const int x = static_cast<int>(fromX + (toX - fromX) * slideMotion);
                const bool featured = (transitioning ? newSlot == 0 : oldSlot == 0) && dockIdx == -1 && !profileFocus;
                // Position and size use the same progress so adjacent cards
                // retain their gap throughout the transition.
                const float phase = clamp01(slideMotion);
                const float fromShape = oldSlot == 0 ? 1.0f : 0.0f;
                const float toShape = newSlot == 0 ? 1.0f : 0.0f;
                const float shape = transitioning ? fromShape + (toShape - fromShape) * phase : fromShape;
                const float cardW = miniSz + miniSz * shape;
                const float cardH = miniSz + (activeH - miniSz) * shape;
                const float cardFloat = 0.0f;
                // Keep the layout grid for static views, but do not quantize
                // animation frames to its 8 px cells: that made movement jump
                // in visible steps and look like a 30 FPS transition.
                const SDL_Rect card{
                    static_cast<int>(std::lround(x)),
                    static_cast<int>(std::lround(listY + (activeH - cardH) / 2.0f + cardFloat)),
                    std::max(8, static_cast<int>(std::lround(cardW))),
                    std::max(8, static_cast<int>(std::lround(cardH)))
                };
                const AppItem& item = items[itemIndex];
                const bool isSuspended = !suspendedTitle.empty() && suspendedTitle == item.title;

                // Keep cover art fully opaque throughout the move. Only the
                // geometry springs; fading the thumbnail made the carousel
                // look dim and slower than its actual motion.
                const SDL_Color cardColor = item.kind == ItemKind::EmulatorSystem
                    ? emulatorCardColor(item.systemId) : SDL_Color{0, 0, 0, 0};
                MadoraDesignEngine::drawPanel(r, card.x, card.y, card.w, card.h, 16, featured, th, 1.0f, cardColor);
                // The card frame rounds at 16 px; inset artwork uses the
                // corresponding 8 px radius so both silhouettes stay parallel.
                SDL_Texture* art = item.coverPath.empty() ? nullptr : texCache.getRounded(r, item.coverPath, 0.0625f, 160);
                if (!art && !item.iconPath.empty()) art = texCache.getRounded(r, item.iconPath, 0.0625f, 160);
                if (art) {
                    SDL_SetTextureAlphaMod(art, 255);
                    const int inset = item.kind == ItemKind::EmulatorSystem ? 0 : 8;
                    SDL_Rect dst{card.x + inset, card.y + inset, std::max(8, card.w - 2 * inset), std::max(8, card.h - 2 * inset)};
                    renderTextureFit(r, art, dst);
                    SDL_SetTextureAlphaMod(art, 255);
                } else {
                    drawMaterialIcon(r, iconFont, materialIconFor(item), card.x + card.w / 2,
                                     card.y + card.h / 2, featured ? th.focusBorder : th.textMuted, 1.0f, featured ? 48 : 32);
                }
                if (featured && isSuspended && card.w > 130) {
                    fillRoundedRect(r, card.x + 8, card.y + 8, 88, 24, 12, {22, 163, 74, 240}, 1.0f);
                    drawText(r, fontSm, "Suspendido", card.x + 52, card.y + 20, {255, 255, 255, 255}, true, true, 1.0f);
                }
            }
            SDL_RenderSetClipRect(r, nullptr);
        }

        // 3. Centered Switcher Pill (strict 8px grid: y = 336, h = 32, x = 156, w = 328)
        const int barW = 328, barH = 32, barX = 156, barY = 336;
        MadoraDesignEngine::drawGridPanel(r, barX, barY, barW, barH, 16, false, th);
        MadoraDesignEngine::drawGridPanel(r, barX + 4, barY + 4, 28, 24, 12, false, th);
        drawText(r, fontSm, "L1", barX + 18, barY + 16, th.textMuted, true, true);
        const char* tabNames[3] = {"Inicio", "Emuladores", "Favoritos"};
        const int tabW[3] = {72, 96, 80};
        int tx = barX + 40;
        for (int t = 0; t < 3; ++t) {
            const bool active = (static_cast<int>(filter) == t);
            if (active) fillRoundedRect(r, tx, barY + 4, tabW[t], 24, 12, {47, 111, 237, 255});
            drawText(r, fontSm, tabNames[t], tx + tabW[t] / 2, barY + 16,
                     active ? SDL_Color{255, 255, 255, 255} : th.textMuted, true, true);
            tx += tabW[t] + 4;
        }
        MadoraDesignEngine::drawGridPanel(r, barX + barW - 32, barY + 4, 28, 24, 12, false, th);
        drawText(r, fontSm, "R1", barX + barW - 18, barY + 16, th.textMuted, true, true);

        // 4. Bottom Footer (strict 8px grid: y = 424..464, safe margin = 16)
        const char* navIcons[] = {"person", "search", "photo_library", "sports_esports", "settings"};
        const char* navLabels[] = {"Perfil", "Buscar", "Multimedia", "Mandos", "Ajustes"};
        const SDL_Color navTints[] = {{47,111,237,255},{217,119,6,255},{177,197,255,255},{225,226,237,255},{225,226,237,255}};
        int dockX = 16;
        for (int i = 0; i < 5; ++i) {
            const float expansion = std::max(0.0f, std::min(1.0f, dockExpansion[i]));
            const int buttonW = static_cast<int>(std::lround(40.0f + 72.0f * expansion));
            const int cx = dockX + 20;
            const int cy = 444;
            const bool active = dockIdx == i;
            MadoraDesignEngine::drawPanel(r, dockX, cy - 20, buttonW, 40, 20, active, th);
            if (i == 0 && !activeAvatarPath.empty()) {
                SDL_Texture* profile = texCache.getRounded(r, activeAvatarPath, 0.49f);
                if (profile) { SDL_Rect d{cx - 16, cy - 16, 32, 32}; SDL_RenderCopy(r, profile, nullptr, &d); }
                else drawMaterialIcon(r, iconFont, navIcons[i], cx, cy, navTints[i], 1.0f, 22);
            } else {
                drawMaterialIcon(r, iconFont, navIcons[i], cx, cy, active ? th.focusBorder : navTints[i], 1.0f, 22);
            }
            if (expansion > 0.04f) {
                const int labelAlpha = static_cast<int>(255.0f * expansion);
                SDL_Color labelColor = active ? th.textPrimary : th.textMuted;
                labelColor.a = static_cast<Uint8>(labelAlpha);
                drawText(r, fontSm, navLabels[i], dockX + 42, cy, labelColor, true, false, expansion);
            }
            dockX += buttonW + 8;
        }
        fillRoundedRect(r, 456, 432, 24, 24, 12, {47, 111, 237, 255}, 1.0f);
        drawText(r, fontSm, "A", 468, 444, {255, 255, 255, 255}, true, true);
        drawText(r, fontSm, "Iniciar", 488, 444, th.textPrimary, false, true);
        MadoraDesignEngine::drawGridPanel(r, 544, 432, 24, 24, 12, false, th);
        drawText(r, fontSm, "+", 556, 444, th.textPrimary, true, true);
        drawText(r, fontSm, "Opciones", 576, 444, th.textPrimary, false, true);
    }
};

} // namespace madora
