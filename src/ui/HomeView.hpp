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
    int drawerFilter = 0;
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
    float backgroundScale = 1.0f;
    float backgroundScaleVelocity = 0.0f;
    float backgroundSpringAccumulator = 0.0f;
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
    motion::CarouselMotion carouselCamera;
    std::string carouselListKey;
    int carouselStepHint = 0;
    int previousFilter = -1;
    float filterMotion = 1.0f;
    float filterPosition = 0.0f;
    float filterVelocity = 0.0f;
    void hintCarouselStep(int direction) { carouselStepHint = direction; }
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
        bgFade.speed = 9.0f;
        oldBgFade.snap(0.0f);
        oldBgFade.speed = 9.0f;
        backgroundScale = 1.0f;
        backgroundScaleVelocity = 0.0f;
        backgroundSpringAccumulator = 0.0f;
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
                const bool recent = std::find(recentIds.begin(), recentIds.end(), item.id) != recentIds.end() &&
                                    (item.kind == ItemKind::RomGame || item.kind == ItemKind::PortGame);
                const bool app = item.kind == ItemKind::SystemApp || item.kind == ItemKind::PortsHub ||
                                 item.kind == ItemKind::CustomWidget || item.kind == ItemKind::UserFolder;
                if ((libraryFilterIdx == 0 && item.kind != ItemKind::EmulatorSystem) || (libraryFilterIdx == 1 && recent) ||
                    (libraryFilterIdx == 2 && app)) out.push_back(item);
            } else if (filter == HomeFilter::Emus) {
                if (item.kind == ItemKind::EmulatorSystem) {
                    out.push_back(item);
                }
            } else if (filter == HomeFilter::Favorites) {
                if (item.kind != ItemKind::EmulatorSystem &&
                    std::find(pinnedIds.begin(), pinnedIds.end(), item.id) != pinnedIds.end())
                    out.push_back(item);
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
        backgroundSpringAccumulator += std::min(std::max(0.0f, dt), 0.05f);
        constexpr float backgroundStep = 1.0f / 120.0f;
        while (backgroundSpringAccumulator >= backgroundStep) {
            const float force = 220.0f * (1.0f - backgroundScale) - 23.0f * backgroundScaleVelocity;
            backgroundScaleVelocity += force * backgroundStep;
            backgroundScale += backgroundScaleVelocity * backgroundStep;
            backgroundSpringAccumulator -= backgroundStep;
        }
        if (std::fabs(1.0f - backgroundScale) < 0.001f && std::fabs(backgroundScaleVelocity) < 0.01f) {
            backgroundScale = 1.0f;
            backgroundScaleVelocity = 0.0f;
        }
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
        const int tabIndex = static_cast<int>(filter);
        if (previousFilter != tabIndex) {
            previousFilter = tabIndex;
            filterMotion = 0.0f;
        }
        filterMotion = std::min(1.0f, filterMotion + dt * 5.5f);
        const float tabStep = std::min(0.05f, std::max(0.0f, dt));
        filterVelocity += (380.0f * (tabIndex - filterPosition) - 28.0f * filterVelocity) * tabStep;
        filterPosition += filterVelocity * tabStep;
        const std::string listKey = visibleItems.empty() ? "" :
            visibleItems.front().id + ":" + std::to_string(itemCount);
        if (listKey != carouselListKey || selectedIdx < 0 || selectedIdx >= itemCount) {
            carouselListKey = listKey;
            carouselCamera.snap(static_cast<float>(std::max(0, selectedIdx)));
        } else {
            const int currentTarget = static_cast<int>(std::lround(carouselCamera.target));
            int currentIndex = ((currentTarget % itemCount) + itemCount) % itemCount;
            int step = selectedIdx - currentIndex;
            if (carouselStepHint != 0 && itemCount > 1 &&
                ((currentIndex + carouselStepHint + itemCount) % itemCount) == selectedIdx)
                step = carouselStepHint;
            else {
                if (step > itemCount / 2) step -= itemCount;
                if (step < -itemCount / 2) step += itemCount;
            }
            carouselCamera.target += static_cast<float>(step);
            carouselCamera.update(dt);
        }
        carouselStepHint = 0;
        if (oldBgFade.current <= 0.01f && oldBgFade.target <= 0.0f) previousBgPath.clear();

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
            backgroundScale = 0.965f;
            backgroundScaleVelocity = 0.0f;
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

    void renderDynamicBackground(SDL_Renderer* r, TextureCache& texCache, const ThemeColors& th,
                                 const std::string& assetsRoot = "./assets") {
        auto drawLayer = [&](const std::string& path, float opacity) {
            if (path.empty() || opacity <= 0.01f) return;
            SDL_Texture* bg = texCache.getBlurred(r, path, 160);
            if (!bg) return;
            SDL_SetTextureAlphaMod(bg, static_cast<Uint8>(std::max(0.0f, std::min(195.0f, opacity * 195.0f))));
            const int width = static_cast<int>(std::lround(688.0f * backgroundScale));
            const int height = static_cast<int>(std::lround(480.0f * backgroundScale));
            SDL_Rect dst{(640 - width) / 2, (480 - height) / 2, width, height};
            SDL_RenderCopy(r, bg, nullptr, &dst);
            SDL_SetTextureAlphaMod(bg, 255);
        };
        drawLayer(previousBgPath, oldBgFade.current);
        drawLayer(activeBgPath, bgFade.current);
        float veil = std::max(bgFade.current, oldBgFade.current);
        if (veil > 0.01f) fillRoundedRect(r, 0, 0, 640, 480, 0, th.bgTop, 0.16f * veil);
        // A pre-rendered, transparent edge haze gives the artwork a soft
        // circular falloff without a full-screen blur pass on the handheld.
        SDL_Texture* haze = texCache.get(r, assetsRoot + (th.darkMode
            ? "/ui/edge-haze-dark.png" : "/ui/edge-haze-light.png"));
        if (haze) {
            SDL_SetTextureAlphaMod(haze, 210);
            SDL_RenderCopy(r, haze, nullptr, nullptr);
            SDL_SetTextureAlphaMod(haze, 255);
        }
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
        fillRoundedRect(r, 10, 10, 620, 460, 30, th.cardBg, alpha);
        drawText(r, fontTitle, "Biblioteca", 32, 24, th.textPrimary, false, false, alpha);
        drawTextRight(r, fontUi, items.empty() ? "Sin juegos" : std::to_string(selected+1)+" de "+std::to_string(items.size()), 604, 30, th.textMuted, alpha);
        const char* names[]={"Todos","Emuladores","Ports","Juegos"};
        const int widths[]={76,120,76,90}; int x=32;
        for(int i=0;i<4;++i) {
            fillRoundedRect(r,x,62,widths[i],32,16,i==drawerFilter?th.focusBorder:th.cardSurface,alpha);
            drawText(r,fontUi,names[i],x+widths[i]/2,78,i==drawerFilter?SDL_Color{16,18,23,255}:th.textMuted,true,true,alpha);
            x+=widths[i]+8;
        }
        const int count=static_cast<int>(items.size());
        const int index=std::clamp(selected,0,std::max(0,count-1));
        const int first=(index/6)*6;
        SDL_Rect clip{20,104,600,286}; SDL_RenderSetClipRect(r,&clip);
        for(int n=0;n<6 && first+n<count;++n) {
            const int i=first+n;
            const int col=n%3, row=n/3;
            const int px=24+col*198, py=112+row*140, w=184, h=132;
            const auto& item=items[i];
            MadoraDesignEngine::drawPanel(r,px,py,w,h,20,i==index,th,alpha,
                item.kind==ItemKind::EmulatorSystem ? emulatorCardColor(item.systemId) : SDL_Color{0,0,0,0});
            const SDL_Color matte = item.kind == ItemKind::EmulatorSystem
                ? emulatorCardColor(item.systemId) : (th.darkMode ? SDL_Color{18,22,31,255} : SDL_Color{244,246,252,255});
            fillRoundedRect(r, px + 4, py + 4, w - 8, h - 8, 18, matte, alpha);
            const auto path=!item.coverPath.empty()?item.coverPath:item.iconPath;
            SDL_Texture* art=path.empty()?nullptr:texCache.getRounded(r,path,0.11f,192);
            if(art) {
                SDL_Rect dst{px+8,py+8,w-16,88};
                SDL_SetTextureAlphaMod(art,static_cast<Uint8>(255*alpha));
                renderTextureFit(r,art,dst);
                SDL_SetTextureAlphaMod(art,255);
            } else drawMaterialIcon(r,iconFont,materialIconFor(item),px+w/2,py+52,th.textPrimary,alpha,30);
            drawTextWrapped(r,fontUi,item.title,px+12,py+104,w-24,1,th.textPrimary,alpha);
            if(i==index) MadoraDesignEngine::drawOutline(r,px-2,py-2,w+4,h+4,22,th.textPrimary,alpha*0.78f);
        }
        SDL_RenderSetClipRect(r,nullptr);
        if(count) {
            const auto& item=items[index];
            drawText(r,fontUi,item.subtitle,32,414,th.textMuted,false,true,alpha);
            drawTextRight(r,fontUi,std::to_string(index+1)+" / "+std::to_string(count),608,414,th.textMuted,alpha);
        } else drawText(r,fontUi,"No hay juegos en este filtro",320,220,th.textMuted,true,true,alpha);
        drawText(r,fontUi,"◀ ▶ Juego · ▲ ▼ Filtro · A Abrir · B Volver",320,450,th.textMuted,true,true,alpha);

        (void)assetsRoot;
    }

    void renderTopBar(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm, TTF_Font* iconFont,
                      const ThemeColors& th, const std::string& assetsRoot,
                      const std::string& activeUser, const std::string& clockStr,
                      int batteryPct, bool wifiOn, const std::string& avatarPath = "", float alphaMul = 1.0f,
                      int notificationCount = 0) {
        (void)fontLg; (void)activeUser; (void)assetsRoot;
        // Madora is a text wordmark throughout the shell; the mascot mark is
        // intentionally reserved for user supplied artwork and never drawn here.
        drawText(r, fontMd, "madora", 24, 28, th.textPrimary, false, true, alphaMul);

        // Discreet Scraper progress pill in Top Bar when active
        if (scraperRunning) {
            drawMaterialIcon(r, iconFont, "image", 336, 32, th.focusBorder, alphaMul, 16);
            fillRoundedRect(r, 352, 28, 40, 8, 4, th.cardBorder, alphaMul);
            const int progressW = 40 * std::max(0, std::min(100, scraperProgressPercent)) / 100;
            if (progressW > 0) fillRoundedRect(r, 352, 28, progressW, 8, 4, th.focusBorder, alphaMul);
        }

        MadoraDesignEngine::drawGlassIcon(r, 412, 20, 24, 24, 8, notificationCount > 0, th, alphaMul);
        MadoraDesignEngine::drawGlassIcon(r, 444, 20, 24, 24, 8, false, th, alphaMul);
        MadoraDesignEngine::drawGlassIcon(r, 476, 20, 24, 24, 8, false, th, alphaMul);
        drawMaterialIcon(r, iconFont, "notifications", 424, 32,
                         notificationCount > 0 ? th.textPrimary : th.textMuted, alphaMul, 18);
        if (notificationCount > 0) fillRoundedRect(r, 432, 22, 6, 6, 3, th.focusBorder, alphaMul);
        drawMaterialIcon(r, iconFont, "wifi", 456, 32, wifiOn ? th.textPrimary : th.textMuted, alphaMul, 18);
        drawMaterialIcon(r, iconFont, "battery_full", 488, 32, th.success, alphaMul, 18);
        drawText(r, fontSm, std::to_string(std::max(0, std::min(100, batteryPct))) + "%", 524, 32, th.textMuted, true, true, alphaMul);
        drawText(r, fontSm, clockStr, 568, 32, th.textPrimary, true, true, alphaMul);
        SDL_Texture* avatar = avatarPath.empty() ? nullptr : texCache.getRounded(r, avatarPath, 0.49f);
        if (avatar) {
            SDL_Rect dst{592, 16, 32, 32};
            SDL_RenderCopy(r, avatar, nullptr, &dst);
        } else {
            MadoraDesignEngine::drawGlassIcon(r, 592, 16, 32, 32, 16, false, th, alphaMul);
            drawMaterialIcon(r, iconFont, "account_circle", 608, 32, th.textMuted, alphaMul, 20);
        }
    }

    // The library uses the same geometry and camera as Home.
    void renderHorizontalCarousel(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontTitle, TTF_Font* fontMd, TTF_Font* fontSm, TTF_Font* iconFont,
                                  const ThemeColors& th, const std::vector<AppItem>& items, int baseY,
                                  const std::string& fallbackIcon = "") {
        if (items.empty()) {
            drawText(r, fontMd, "No hay juegos en esta biblioteca", 32, baseY + 64, th.textMuted);
            return;
        }
        const int selected = std::max(0, std::min(selectedIdx, static_cast<int>(items.size()) - 1));
        const int base = static_cast<int>(std::floor(carouselCamera.position));
        const float fraction = carouselCamera.position - base;
        drawText(r, fontTitle, items[selected].title, 16, 152, th.textPrimary);
        const SDL_Rect clip{16, baseY, 608, motion::ActiveHeight};
        SDL_RenderSetClipRect(r, &clip);
        const int nearStart[] = {0, 1, -1, 2, -2, 3, 4, 5, -3};
        const int nearEnd[] = {1, 0, 2, -1, 3, -2, 4, 5, -3};
        const int* offsets = fraction < 0.5f ? nearStart : nearEnd;
        const int count = static_cast<int>(items.size());
        for (int i = 0; i < 8; ++i) {
            const int slot = offsets[i];
            const int index = ((base + slot) % count + count) % count;
            const auto g = motion::cardAt(slot, fraction, baseY);
            if (g.x + g.w < 16 || g.x > 624) continue;
            const SDL_Rect card{static_cast<int>(std::lround(g.x)), static_cast<int>(std::lround(g.y)),
                                static_cast<int>(std::lround(g.w)), static_cast<int>(std::lround(g.h))};
            const AppItem& item = items[index];
            MadoraDesignEngine::drawPanel(r, card.x, card.y, card.w, card.h, 16, index == selected, th);
            SDL_Texture* art = item.coverPath.empty() ? nullptr : texCache.getRounded(r, item.coverPath, 0.0625f, 160);
            if (!art && !item.iconPath.empty()) art = texCache.getRounded(r, item.iconPath, 0.0625f, 160);
            if (!art && !fallbackIcon.empty()) art = texCache.getRounded(r, fallbackIcon, 0.0625f, 160);
            if (art) {
                SDL_SetTextureAlphaMod(art, 255);
                SDL_Rect dst{card.x + 8, card.y + 8, std::max(8, card.w - 16), std::max(8, card.h - 16)};
                renderTextureFit(r, art, dst);
            } else {
                drawMaterialIcon(r, iconFont, materialIconFor(item), card.x + card.w / 2,
                                 card.y + card.h / 2, index == selected ? th.focusBorder : th.textMuted);
            }
        }
        SDL_RenderSetClipRect(r, nullptr);
        drawText(r, fontSm, "Y: Fijar  ·  B: Volver", 16, 376, th.textMuted);
    }

    void render(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm, TTF_Font* iconFont,
                const ThemeColors& th, const std::vector<AppItem>& allItems, const std::string& assetsRoot,
                const std::vector<std::string>& pinnedIds,
                const std::string& suspendedTitle = "",
                const std::vector<std::string>& recentIds = {},
                const std::string& activeAvatarPath = "", int layout = 0) {
        auto items = filteredItems(allItems, pinnedIds, recentIds);
        if (layout != 0 && filter == HomeFilter::Home) {
            const int count = static_cast<int>(items.size());
            const int selected = count ? std::max(0, std::min(selectedIdx, count - 1)) : 0;
            if (layout == 2) {
                drawText(r, fontLg, "Biblioteca", 20, 68, th.textPrimary);
                const int first = std::max(0, selected - 5);
                for (int i = first; i < count && i < first + 7; ++i) {
                    const int y = 110 + (i - first) * 44;
                    if (i == selected) fillRoundedRect(r, 16, y, 608, 38, 19, th.focusBorder);
                    const SDL_Color fg = i == selected ? (th.darkMode ? SDL_Color{11,14,23,255} : SDL_Color{255,255,255,255}) : th.textPrimary;
                    drawTextWrapped(r, fontMd, items[i].title, 32, y + 8, 410, 1, fg);
                    drawTextRight(r, fontSm, items[i].subtitle, 600, y + 10, fg);
                }
            } else if (count) {
                drawText(r, fontLg, "Inicio", 20, 64, th.textPrimary);
                const int first = (selected / 6) * 6;
                for (int n = 0; n < 6 && first + n < count; ++n) {
                    const auto& item = items[first + n];
                    const int x = 16 + (n % 3) * 204, y = 106 + (n / 3) * 150;
                    MadoraDesignEngine::drawPanel(r, x, y, 196, 142, 24, first + n == selected, th);
                    SDL_Texture* cover = item.coverPath.empty() ? nullptr : texCache.getRounded(r, item.coverPath, 0.08f, 160);
                    if (!cover && !item.iconPath.empty()) cover = texCache.getRounded(r, item.iconPath, 0.08f, 160);
                    if (cover) { SDL_Rect dst{x + 10,y + 8,176,96}; renderTextureFit(r, cover, dst); }
                    else drawMaterialIcon(r, iconFont, materialIconFor(item), x + 98, y + 56, th.focusBorder, 1.0f, 38);
                    drawTextWrapped(r, fontSm, item.title, x + 12, y + 112, 172, 1, th.textPrimary);
                }
            } else drawText(r, fontMd, "Tu biblioteca aparecerá aquí", 20, 110, th.textMuted);
            drawText(r, fontSm, "L1 / R1 Cambiar sección     A Iniciar     Ajustes en el menú", 20, 446, th.textMuted);
            return;
        }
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
        const float textMotion = 1.0f;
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

            const int pillW = Grid640x480::snap(std::max(104, std::min(208, static_cast<int>(systemLine.size()) * 7 + 32)));
            fillRoundedRect(r, 16 + textShift, 112, pillW, 30, 15, th.focusBorder, textMotion);
            const SDL_Color chipText = th.darkMode ? SDL_Color{11, 14, 23, 255} : SDL_Color{255, 255, 255, 255};
            drawText(r, fontSm, systemLine, 16 + textShift + pillW / 2, 127, chipText, true, true, textMotion);
            drawText(r, fontSm, isSuspended ? "Suspendido · listo para continuar" :
                     (item.kind == ItemKind::PortGame ? "PortMaster · Listo para jugar" : "Jugado recientemente"),
                     16 + textShift + pillW + 8, 127, th.textMuted, false, true, textMotion);

            drawText(r, fontLg, fitText(fontLg, item.title, 488), 16 + textShift + static_cast<int>((1-filterMotion)*12), 156, th.textPrimary, false, true, textMotion);

            fillRoundedRect(r, 528, 128, 96, 32, 16, {22, 163, 74, 255}, textMotion);
            drawMaterialIcon(r, iconFont, "play_arrow", 548, 144, {10, 34, 20, 255}, textMotion, 20);
            drawText(r, fontMd, isSuspended ? "Seguir" : "Jugar", 584, 144, {10, 34, 20, 255}, true, true, textMotion);
        } else {
            const char* emptyHdr = filter == HomeFilter::Emus ? "Emuladores" :
                                   (filter == HomeFilter::Favorites ? "Favoritos" : "Madora");
            drawText(r, fontLg, emptyHdr, 16, 144, th.textPrimary, false, true);
        }
        if (editMode) drawTextRight(r, fontSm, "A mover · B terminar", 624, 56, th.focusBorder);

        // 2. Horizontal carousel (strict 8px grid: active 188x124 centered at x=226,y=184; neighbors 94x94 at y=200; gap=16)
        const int activeX = motion::ActiveX, listY = motion::CarouselY, activeW = motion::ActiveWidth,
                  activeH = motion::ActiveHeight, miniSz = motion::MiniSize, gap = motion::Gap;
        if (items.empty()) {
            MadoraDesignEngine::drawGridPanel(r, 16, listY, 360, activeH, 16, false, th);
            drawText(r, fontSm, filter == HomeFilter::Favorites ? "Marca juegos con Y para verlos aquí" : "Tu biblioteca aparecerá aquí",
                     196, listY + activeH / 2, th.textMuted, true, true);
        } else {
            const int base = static_cast<int>(std::floor(carouselCamera.position));
            const float fraction = carouselCamera.position - base;
            const SDL_Rect carouselClip{16, listY, 608, activeH};
            SDL_RenderSetClipRect(r, &carouselClip);
            // Each logical slot is drawn once, even for a short library.
            const int nearStart[] = {0, 1, -1, 2, -2, 3, 4, 5, -3};
            const int nearEnd[] = {1, 0, 2, -1, 3, -2, 4, 5, -3};
            const int* offsets = fraction < 0.5f ? nearStart : nearEnd;
            for (int i = 0; i < 8; ++i) {
                const int slot = offsets[i];
                const int count = static_cast<int>(items.size());
                const int itemIndex = ((base + slot) % count + count) % count;
                const auto geom = motion::cardAt(slot, fraction, listY);
                if (geom.x + geom.w < 16 || geom.x > 624) continue;
                const bool featured = itemIndex == first && dockIdx == -1 && !profileFocus;
                const SDL_Rect card{
                    static_cast<int>(std::lround(geom.x)), static_cast<int>(std::lround(geom.y)),
                    static_cast<int>(std::lround(geom.w)), static_cast<int>(std::lround(geom.h))
                };
                const AppItem& item = items[itemIndex];
                const bool isSuspended = !suspendedTitle.empty() && suspendedTitle == item.title;

                // Keep cover art fully opaque throughout the move. Only the
                // geometry springs; fading the thumbnail made the carousel
                // look dim and slower than its actual motion.
                const SDL_Color cardColor = item.kind == ItemKind::EmulatorSystem
                    ? emulatorCardColor(item.systemId) : SDL_Color{0, 0, 0, 0};
                MadoraDesignEngine::drawPanel(r, card.x, card.y, card.w, card.h, 24, featured, th, 1.0f, cardColor);
                // Give transparent icon pixels a stable matte so the moving
                // scene cannot show through the artwork and muddy its edges.
                const SDL_Color artworkMatte = item.kind == ItemKind::EmulatorSystem
                    ? emulatorCardColor(item.systemId) : (th.darkMode ? SDL_Color{18,22,31,255} : SDL_Color{244,246,252,255});
                fillRoundedRect(r, card.x + 3, card.y + 3, std::max(1, card.w - 6),
                                std::max(1, card.h - 6), 21, artworkMatte, 1.0f);
                // The card frame rounds at 16 px; inset artwork uses the
                // corresponding 8 px radius so both silhouettes stay parallel.
                const float artworkRadius = item.kind == ItemKind::EmulatorSystem ? 0.18f : 0.11f;
                SDL_Texture* art = item.coverPath.empty() ? nullptr : texCache.getRounded(r, item.coverPath, artworkRadius, 160);
                if (!art && !item.iconPath.empty()) art = texCache.getRounded(r, item.iconPath, artworkRadius, 160);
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
                if (featured) {
                    fillRoundedRect(r, card.x + 18, card.y + 8,
                        std::max(20, card.w - 36), 3, 2, {255,255,255,255}, 0.20f);
                    MadoraDesignEngine::drawOutline(r, card.x - 2, card.y - 2,
                        card.w + 4, card.h + 4, 26, {255,255,255,255}, 0.35f);
                }
                if (featured && isSuspended && card.w > 130) {
                    fillRoundedRect(r, card.x + 8, card.y + 8, 88, 24, 12, {22, 163, 74, 240}, 1.0f);
                    drawText(r, fontSm, "Suspendido", card.x + 52, card.y + 20, {255, 255, 255, 255}, true, true, 1.0f);
                }
            }
            SDL_RenderSetClipRect(r, nullptr);
        }

        // 3. Centered Switcher Pill (strict 8px grid: y = 336, h = 32, x = 156, w = 328)
        const int barW = 388, barH = 42, barX = 126, barY = 354;
        MadoraDesignEngine::drawGridPanel(r, barX, barY, barW, barH, 21, false, th);
        fillRoundedRect(r, barX + 6, barY + 6, 34, 30, 15, th.cardBg, 0.96f);
        drawText(r, fontSm, "L1", barX + 21, barY + 21, th.textMuted, true, true);
        const char* tabNames[3] = {"Inicio", "Emuladores", "Favoritos"};
        const int tabW[3] = {80, 112, 96};
        const int starts[3] = {barX + 44, barX + 128, barX + 244};
        const float fp = std::clamp(filterPosition, 0.0f, 2.0f);
        const int lo = std::min(1, static_cast<int>(fp));
        const float mix = fp - lo;
        const int hx = static_cast<int>(starts[lo] + (starts[lo+1]-starts[lo])*mix);
        const int hw = static_cast<int>(tabW[lo] + (tabW[lo+1]-tabW[lo])*mix);
        fillRoundedRect(r, hx, barY+5, hw, 32, 16, th.focusBorder);
        for (int t = 0; t < 3; ++t) {
            const bool active = (static_cast<int>(filter) == t);
            drawText(r, fontSm, tabNames[t], starts[t] + tabW[t] / 2, barY + 21,
                     active ? (th.darkMode ? SDL_Color{11, 14, 23, 255} : SDL_Color{255, 255, 255, 255}) : th.textMuted, true, true);
        }
        fillRoundedRect(r, barX + barW - 40, barY + 6, 34, 30, 15, th.cardBg, 0.96f);
        drawText(r, fontSm, "R1", barX + barW - 23, barY + 21, th.textMuted, true, true);

        // 4. Bottom Footer (strict 8px grid: y = 424..464, safe margin = 16)
        const char* navIcons[] = {"person", "install_desktop", "photo_library", "sports_esports", "settings"};
        const char* navLabels[] = {"Perfil", "Tienda", "Multimedia", "Mandos", "Ajustes"};
        const SDL_Color navTints[] = {{47,111,237,255},{217,119,6,255},{177,197,255,255},{225,226,237,255},{225,226,237,255}};
        int dockX = 16;
        for (int i = 0; i < 5; ++i) {
            const float expansion = std::max(0.0f, std::min(1.0f, dockExpansion[i]));
            const int buttonW = static_cast<int>(std::lround(40.0f + 72.0f * expansion));
            const int cx = dockX + 20;
            const int cy = 444;
            const bool active = dockIdx == i;
            MadoraDesignEngine::drawPanel(r, dockX, cy - 20, buttonW, 40, 20, active, th);
            MadoraDesignEngine::drawGlassIcon(r, cx - 16, cy - 16, 32, 32, 12, active, th, 1.0f);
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
