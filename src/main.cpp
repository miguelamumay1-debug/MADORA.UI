#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_mixer.h>
#include <vector>
#include <string>
#include <filesystem>

#include "core/Types.hpp"
#include "core/AudioManager.hpp"
#include "core/SystemBackend.hpp"
#include "core/PortManager.hpp"
#include "ui/Animations.hpp"
#include "ui/DrawUtils.hpp"
#include "ui/TextureCache.hpp"
#include "ui/HomeView.hpp"
#include "ui/SettingsView.hpp"
#include "ui/StoreView.hpp"
#include "ui/KeyboardModal.hpp"

using namespace madora;
namespace fs = std::filesystem;

static std::string findAssetsRoot() {
    if (fs::exists("./assets")) return "./assets";
    if (fs::exists("/opt/madora/assets")) return "/opt/madora/assets";
    return "../assets";
}

static std::string findFontPath(const std::string& assetsRoot) {
    const char* candidates[] = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf"
    };
    std::string local = assetsRoot + "/fonts/madora.ttf";
    if (fs::exists(local)) return local;
    for (const char* p : candidates) {
        if (fs::exists(p)) return p;
    }
    return "";
}

int main(int argc, char* argv[]) {
    (void)argc; (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) < 0) {
        return 1;
    }
    IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
    TTF_Init();

    SDL_Window* window = SDL_CreateWindow(
        "Madora UI",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        640, 480,
        SDL_WINDOW_SHOWN
    );
    SDL_Renderer* renderer = SDL_CreateRenderer(
        window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    );
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_RenderSetLogicalSize(renderer, 640, 480);

    std::string assetsRoot = findAssetsRoot();
    std::string fontPath = findFontPath(assetsRoot);
    TTF_Font* fontLg = TTF_OpenFont(fontPath.c_str(), 28);
    TTF_Font* fontMd = TTF_OpenFont(fontPath.c_str(), 18);
    TTF_Font* fontSm = TTF_OpenFont(fontPath.c_str(), 14);

    AudioManager audio;
    audio.init(assetsRoot);
    audio.setMasterVolume(80);
    audio.play("startup");

    MadoraConfig cfg;
    if (fs::exists("./ports")) cfg.portsDirectory = "./ports";
    if (fs::exists(assetsRoot + "/widgets")) cfg.widgetsDirectory = assetsRoot + "/widgets";

    ThemeColors theme;
    TextureCache texCache;
    HomeView home;
    home.initAnims();
    SettingsView settings;
    StoreView store;
    store.loadCatalog();
    KeyboardModal keyboard;

    std::vector<AppItem> allItems;
    auto rebuildItems = [&]() {
        allItems.clear();
        allItems.push_back({"store", "Madora Store", "Download Ports & Apps", assetsRoot + "/icons/icon_store.png", "", ItemKind::StoreApp, 1, 1, true});
        allItems.push_back({"ports_hub", "PortMaster", "All Installed Ports", assetsRoot + "/icons/icon_ports.png", "", ItemKind::PortsHub, 1, 1, true});
        allItems.push_back({"music_player", "Music", "Ambient Audio", assetsRoot + "/icons/icon_music.png", "", ItemKind::SystemApp, 1, 1, true});
        allItems.push_back({"apps_hub", "Apps", "Utilities & Media", assetsRoot + "/icons/icon_apps.png", "", ItemKind::SystemApp, 1, 1, true});

        for (auto& p : PortManager::scanPorts(cfg.portsDirectory, assetsRoot)) {
            allItems.push_back(p);
        }
        for (auto& w : PortManager::scanCustomWidgets(cfg.widgetsDirectory)) {
            allItems.push_back(w);
        }
    };
    rebuildItems();

    bool running = true;
    ScreenState state = ScreenState::BootIntro;
    float bootTimer = 0.0f;
    float tintFadeAlpha = 0.0f;
    std::string pendingLaunchCmd;

    settings.onOpenSearch = [&]() {
        keyboard.open("Search Settings (FN+X)", settings.searchQuery, false,
            [&](const std::string& q) { settings.searchQuery = q; },
            nullptr);
    };
    settings.onConnectWifiPrompt = [&](const std::string& ssid) {
        keyboard.open("Password for " + ssid, "", true,
            [&, ssid](const std::string& pass) {
                if (SystemBackend::connectWifi(ssid, pass)) audio.play("select");
                else audio.play("error");
            },
            nullptr);
    };
    settings.onOpenEditHome = [&]() {
        settings.anim.close();
        state = ScreenState::Home;
        home.editMode = true;
    };
    settings.onRefreshPorts = rebuildItems;
    settings.onQuitApp = [&]() { running = false; };
    store.onPortInstalled = rebuildItems;
    settings.buildCategories(cfg, audio);

    Uint64 lastTick = SDL_GetPerformanceCounter();
    Uint64 freq = SDL_GetPerformanceFrequency();
    std::string wifiSsid;
    bool wifiConnected = SystemBackend::isWifiConnected(wifiSsid);
    int batteryPct = SystemBackend::getBatteryPercent();
    float statusPollTimer = 0.0f;

    while (running) {
        Uint64 now = SDL_GetPerformanceCounter();
        float dt = static_cast<float>(now - lastTick) / static_cast<float>(freq);
        if (dt > 0.05f) dt = 0.05f;
        lastTick = now;

        statusPollTimer += dt;
        if (statusPollTimer >= 5.0f) {
            statusPollTimer = 0.0f;
            wifiConnected = SystemBackend::isWifiConnected(wifiSsid);
            batteryPct = SystemBackend::getBatteryPercent();
        }

        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) {
                running = false;
                break;
            }
            if (keyboard.anim.active) {
                keyboard.handleInput(e, audio);
                continue;
            }
            if (state == ScreenState::Settings && settings.anim.active) {
                if (!settings.handleInput(e, audio)) {
                    state = ScreenState::Home;
                }
                continue;
            }
            if (state == ScreenState::Store && store.anim.active) {
                if (!store.handleInput(e, audio, cfg.portsDirectory)) {
                    state = ScreenState::Home;
                }
                continue;
            }

            if (state == ScreenState::Home && e.type == SDL_KEYDOWN) {
                auto visible = home.filteredItems(allItems);
                int count = static_cast<int>(visible.size());
                switch (e.key.keysym.sym) {
                    case SDLK_LEFT:
                        if (home.dockIdx == -1) {
                            if (count > 0) home.selectedIdx = (home.selectedIdx - 1 + count) % count;
                        } else {
                            home.dockIdx = (home.dockIdx - 1 + 6) % 6;
                        }
                        audio.play("move");
                        break;
                    case SDLK_RIGHT:
                        if (home.dockIdx == -1) {
                            if (count > 0) home.selectedIdx = (home.selectedIdx + 1) % count;
                        } else {
                            home.dockIdx = (home.dockIdx + 1) % 6;
                        }
                        audio.play("move");
                        break;
                    case SDLK_DOWN:
                        if (home.dockIdx == -1) {
                            if (home.selectedIdx + 4 < count) home.selectedIdx += 4;
                            else home.dockIdx = 0;
                        }
                        audio.play("move");
                        break;
                    case SDLK_UP:
                        if (home.dockIdx != -1) {
                            home.dockIdx = -1;
                        } else if (home.selectedIdx - 4 >= 0) {
                            home.selectedIdx -= 4;
                        }
                        audio.play("move");
                        break;
                    case SDLK_TAB: // Switch filter All / Ports / Apps
                        home.filter = static_cast<HomeFilter>((static_cast<int>(home.filter) + 1) % 3);
                        home.selectedIdx = 0;
                        audio.play("move");
                        break;
                    case SDLK_RETURN:
                    case SDLK_z: // A button
                        if (home.dockIdx == 4) {
                            audio.play("select");
                            settings.buildCategories(cfg, audio);
                            settings.anim.open();
                            state = ScreenState::Settings;
                        } else if (home.dockIdx == 5) {
                            audio.play("select");
                            home.editMode = !home.editMode;
                        } else if (home.dockIdx == 1) {
                            audio.play("select");
                            home.filter = HomeFilter::Ports;
                            home.dockIdx = -1;
                            home.selectedIdx = 0;
                        } else if (home.dockIdx == 0) {
                            audio.play("select");
                            home.filter = HomeFilter::All;
                            home.dockIdx = -1;
                        } else if (home.dockIdx == -1 && home.selectedIdx < count) {
                            const auto& chosen = visible[home.selectedIdx];
                            if (chosen.kind == ItemKind::StoreApp) {
                                audio.play("select");
                                store.anim.open();
                                state = ScreenState::Store;
                            } else if (chosen.kind == ItemKind::PortsHub) {
                                audio.play("select");
                                home.filter = HomeFilter::Ports;
                                home.selectedIdx = 0;
                            } else if (!chosen.launchCmd.empty()) {
                                audio.play("open");
                                audio.pauseBgm();
                                pendingLaunchCmd = chosen.launchCmd;
                                tintFadeAlpha = 0.0f;
                                state = ScreenState::LaunchingFadeOut;
                            }
                        }
                        break;
                    case SDLK_ESCAPE:
                    case SDLK_x: // B button
                        if (home.editMode) {
                            home.editMode = false;
                            audio.play("back");
                        } else {
                            audio.play("select");
                            settings.buildCategories(cfg, audio);
                            settings.anim.open();
                            state = ScreenState::Settings;
                        }
                        break;
                    default: break;
                }
            }
        }

        // Update animations
        if (state == ScreenState::BootIntro) {
            bootTimer += dt;
            if (bootTimer >= 1.6f) {
                state = ScreenState::Home;
                audio.startBgm();
            }
        } else if (state == ScreenState::LaunchingFadeOut) {
            tintFadeAlpha = clamp01(tintFadeAlpha + dt * 3.5f);
            if (tintFadeAlpha >= 1.0f) {
                PortManager::launchPort(pendingLaunchCmd);
                pendingLaunchCmd.clear();
                audio.resumeBgm();
                state = ScreenState::ReturningFadeIn;
            }
        } else if (state == ScreenState::ReturningFadeIn) {
            tintFadeAlpha = clamp01(tintFadeAlpha - dt * 3.0f);
            if (tintFadeAlpha <= 0.0f) {
                state = ScreenState::Home;
            }
        }

        home.update(dt, static_cast<int>(allItems.size()));
        settings.anim.update(dt);
        store.anim.update(dt);
        keyboard.anim.update(dt);

        // Render
        setColor(renderer, theme.bgTop);
        SDL_RenderClear(renderer);

        if (state == ScreenState::BootIntro) {
            float p = easeOutBack(std::min(1.0f, bootTimer / 0.85f));
            float fadeOut = (bootTimer > 1.25f) ? clamp01(1.0f - (bootTimer - 1.25f) / 0.35f) : 1.0f;
            int bw = static_cast<int>(240 * p);
            int bh = static_cast<int>(84 * p);
            int bx = (640 - bw) / 2;
            int by = (480 - bh) / 2;
            drawSoftShadow(renderer, bx, by, bw, bh, 42, theme.shadow, fadeOut);
            fillRoundedRect(renderer, bx, by, bw, bh, 42, theme.cardBg, fadeOut);
            drawRoundedRectBorder(renderer, bx, by, bw, bh, 42, 2, theme.focusBorder, fadeOut);
            drawText(renderer, fontLg, "Madora", 320, 240, theme.textPrimary, true, true);
        } else {
            home.render(renderer, texCache, fontLg, fontMd, fontSm, theme, allItems, assetsRoot);
            home.renderTopBar(renderer, fontLg, fontSm, theme,
                              SystemBackend::getClockString(cfg.clock24h), batteryPct, wifiConnected);

            if (settings.anim.active) {
                settings.render(renderer, fontLg, fontMd, fontSm, theme);
                home.renderTopBar(renderer, fontLg, fontSm, theme,
                                  SystemBackend::getClockString(cfg.clock24h), batteryPct, wifiConnected, settings.anim.alpha());
            }
            if (store.anim.active) {
                store.render(renderer, fontLg, fontMd, fontSm, theme);
                home.renderTopBar(renderer, fontLg, fontSm, theme,
                                  SystemBackend::getClockString(cfg.clock24h), batteryPct, wifiConnected, store.anim.alpha());
            }
            if (keyboard.anim.active) {
                keyboard.render(renderer, fontMd, fontSm, theme);
            }

            if (cfg.showFps && dt > 0.0f) {
                int fps = static_cast<int>(1.0f / dt);
                drawText(renderer, fontSm, std::to_string(fps) + " FPS", 580, 456, theme.textMuted);
            }

            // Soft tinted fade-out / fade-in overlay on port launch & return
            if (state == ScreenState::LaunchingFadeOut || state == ScreenState::ReturningFadeIn) {
                fillRoundedRect(renderer, 0, 0, 640, 480, 0, theme.tintOverlay, tintFadeAlpha);
            }
        }

        SDL_RenderPresent(renderer);
    }

    texCache.clear();
    audio.shutdown();
    if (fontLg) TTF_CloseFont(fontLg);
    if (fontMd) TTF_CloseFont(fontMd);
    if (fontSm) TTF_CloseFont(fontSm);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    TTF_Quit();
    IMG_Quit();
    SDL_Quit();
    return 0;
}
