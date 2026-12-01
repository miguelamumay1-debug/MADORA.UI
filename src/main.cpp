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
#include "core/EmulatorManager.hpp"
#include "core/InputManager.hpp"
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

    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    auto createWindowAndRenderer = [&]() {
        window = SDL_CreateWindow(
            "Madora UI",
            SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
            640, 480,
            SDL_WINDOW_SHOWN
        );
        renderer = SDL_CreateRenderer(
            window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
        );
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_RenderSetLogicalSize(renderer, 640, 480);
    };
    createWindowAndRenderer();

    std::string assetsRoot = findAssetsRoot();
    std::string fontPath = findFontPath(assetsRoot);
    TTF_Font* fontLg = TTF_OpenFont(fontPath.c_str(), 26);
    TTF_Font* fontMd = TTF_OpenFont(fontPath.c_str(), 17);
    TTF_Font* fontSm = TTF_OpenFont(fontPath.c_str(), 13);

    MadoraConfig cfg;
    if (fs::exists("/roms2") && !fs::exists("/roms/ports")) {
        cfg.romsRoot = "/roms2";
        cfg.portsDirectory = "/roms2/ports";
        cfg.widgetsDirectory = "/roms2/madora/widgets";
    }
    if (fs::exists("./ports")) cfg.portsDirectory = "./ports";
    if (fs::exists(assetsRoot + "/widgets")) cfg.widgetsDirectory = assetsRoot + "/widgets";

    AudioManager audio;
    audio.init(assetsRoot);
    audio.setMasterVolume(cfg.systemVolume);
    audio.play("startup");

    InputManager input;
    input.init();

    ThemeColors theme;
    TextureCache texCache;
    HomeView home;
    home.initAnims();
    SettingsView settings;
    StoreView store;
    store.loadCatalog(assetsRoot);
    KeyboardModal keyboard;

    std::vector<AppItem> allItems;
    std::vector<AppItem> currentRoms;
    std::string currentEmuTitle;
    PopupTransition emuPopup;

    auto rebuildItems = [&]() {
        allItems.clear();
        std::string aroaSh = PortManager::findAroaScript(cfg.portsDirectory);
        allItems.push_back({"store", "Madora Store", "Download Ports & Apps", assetsRoot + "/icons/glyph_store.png", "", "", "", ItemKind::StoreApp, 1, 1, true});
        allItems.push_back({"ports_hub", "PortMaster", "All Installed Ports", assetsRoot + "/icons/glyph_ports.png", "", "", "", ItemKind::PortsHub, 1, 1, true});
        allItems.push_back({"music_player", "Music (ArOa)", "ArOa Player", assetsRoot + "/icons/glyph_music.png", "", aroaSh, "", ItemKind::SystemApp, 1, 1, true});
        allItems.push_back({"apps_hub", "Apps", "Utilities & Media", assetsRoot + "/icons/glyph_apps.png", "", "", "", ItemKind::SystemApp, 1, 1, true});

        for (auto& p : PortManager::scanPorts(cfg.portsDirectory, assetsRoot)) {
            allItems.push_back(p);
        }
        for (auto& emu : EmulatorManager::scanInstalledEmulators(cfg.romsRoot, assetsRoot)) {
            allItems.push_back(emu);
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
    float powerFadeAlpha = 0.0f;
    std::string pendingLaunchCmd;
    bool pendingIsRom = false;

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
    settings.onSwapABChanged = [&](bool swapped) { input.swapAB = swapped; };
    settings.onRefreshPorts = rebuildItems;
    settings.onQuitApp = [&]() { running = false; };
    settings.onRebootAnim = [&]() {
        settings.anim.close();
        audio.pauseBgm();
        audio.play("back");
        powerFadeAlpha = 0.0f;
        state = ScreenState::RebootFadeOut;
    };
    settings.onShutdownAnim = [&]() {
        settings.anim.close();
        audio.pauseBgm();
        audio.play("back");
        powerFadeAlpha = 0.0f;
        state = ScreenState::PowerOffFadeOut;
    };
    store.onPortInstalled = rebuildItems;
    settings.buildCategories(cfg, audio);

    Uint64 lastTick = SDL_GetPerformanceCounter();
    Uint64 freq = SDL_GetPerformanceFrequency();
    std::string wifiSsid;
    bool wifiConnected = SystemBackend::isWifiConnected(wifiSsid);
    int batteryPct = SystemBackend::getBatteryPercent();
    float statusPollTimer = 0.0f;
    std::vector<NavAction> actions;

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

        bool quitEv = false;
        input.poll(dt, actions, quitEv);
        if (quitEv) running = false;

        for (NavAction act : actions) {
            if (state == ScreenState::BootIntro) {
                if ((act == NavAction::A || act == NavAction::Start) && bootTimer > 0.5f) {
                    bootTimer = 2.6f;
                }
                continue;
            }
            if (state == ScreenState::PowerOffFadeOut || state == ScreenState::RebootFadeOut) {
                continue;
            }
            if (act == NavAction::QuitCombo) {
                audio.play("back");
                if (state == ScreenState::EmulatorGames) {
                    emuPopup.close();
                    home.selectedIdx = 0;
                    home.scrollY.snap(0.0f);
                    state = ScreenState::Home;
                } else if (state == ScreenState::Settings && settings.anim.active) {
                    settings.anim.close();
                    state = ScreenState::Home;
                } else if (state == ScreenState::Store && store.anim.active) {
                    store.anim.close();
                    state = ScreenState::Home;
                } else {
                    audio.pauseBgm();
                    powerFadeAlpha = 0.0f;
                    state = ScreenState::PowerOffFadeOut;
                }
                continue;
            }
            if (keyboard.anim.active) {
                keyboard.handleAction(act, audio);
                continue;
            }
            if (state == ScreenState::Settings && settings.anim.active) {
                if (!settings.handleAction(act, audio)) {
                    state = ScreenState::Home;
                }
                continue;
            }
            if (state == ScreenState::Store && store.anim.active) {
                if (!store.handleAction(act, audio, cfg.portsDirectory)) {
                    state = ScreenState::Home;
                }
                continue;
            }
            if (state == ScreenState::EmulatorGames) {
                int count = static_cast<int>(currentRoms.size());
                switch (act) {
                    case NavAction::Left:
                        if (count > 0) home.selectedIdx = (home.selectedIdx - 1 + count) % count;
                        home.ensureVisible(home.selectedIdx);
                        audio.play("move");
                        break;
                    case NavAction::Right:
                        if (count > 0) home.selectedIdx = (home.selectedIdx + 1) % count;
                        home.ensureVisible(home.selectedIdx);
                        audio.play("move");
                        break;
                    case NavAction::Down:
                        if (home.selectedIdx + 4 < count) {
                            home.selectedIdx += 4;
                            home.ensureVisible(home.selectedIdx);
                            audio.play("move");
                        }
                        break;
                    case NavAction::Up:
                        if (home.selectedIdx - 4 >= 0) {
                            home.selectedIdx -= 4;
                            home.ensureVisible(home.selectedIdx);
                            audio.play("move");
                        }
                        break;
                    case NavAction::A:
                        if (count > 0 && home.selectedIdx < count) {
                            audio.play("open");
                            audio.pauseBgm();
                            pendingLaunchCmd = currentRoms[home.selectedIdx].launchCmd;
                            pendingIsRom = true;
                            tintFadeAlpha = 0.0f;
                            state = ScreenState::LaunchingFadeOut;
                        }
                        break;
                    case NavAction::B:
                        audio.play("back");
                        emuPopup.close();
                        home.selectedIdx = 0;
                        home.scrollY.snap(0.0f);
                        state = ScreenState::Home;
                        break;
                    default: break;
                }
                continue;
            }

            if (state == ScreenState::Home) {
                auto visible = home.filteredItems(allItems);
                int count = static_cast<int>(visible.size());
                switch (act) {
                    case NavAction::Left:
                        if (home.dockIdx == -1) {
                            if (count > 0) home.selectedIdx = (home.selectedIdx - 1 + count) % count;
                            home.ensureVisible(home.selectedIdx);
                        } else {
                            home.dockIdx = (home.dockIdx - 1 + 6) % 6;
                        }
                        audio.play("move");
                        break;
                    case NavAction::Right:
                        if (home.dockIdx == -1) {
                            if (count > 0) home.selectedIdx = (home.selectedIdx + 1) % count;
                            home.ensureVisible(home.selectedIdx);
                        } else {
                            home.dockIdx = (home.dockIdx + 1) % 6;
                        }
                        audio.play("move");
                        break;
                    case NavAction::Down:
                        if (home.dockIdx == -1) {
                            if (home.selectedIdx + 4 < count) {
                                home.selectedIdx += 4;
                                home.ensureVisible(home.selectedIdx);
                            } else {
                                home.dockIdx = 0;
                            }
                        }
                        audio.play("move");
                        break;
                    case NavAction::Up:
                        if (home.dockIdx != -1) {
                            home.dockIdx = -1;
                        } else if (home.selectedIdx - 4 >= 0) {
                            home.selectedIdx -= 4;
                            home.ensureVisible(home.selectedIdx);
                        }
                        audio.play("move");
                        break;
                    case NavAction::L1:
                        home.filter = static_cast<HomeFilter>((static_cast<int>(home.filter) + 3) % 4);
                        home.selectedIdx = 0;
                        home.scrollY.snap(0.0f);
                        audio.play("move");
                        break;
                    case NavAction::R1:
                        home.filter = static_cast<HomeFilter>((static_cast<int>(home.filter) + 1) % 4);
                        home.selectedIdx = 0;
                        home.scrollY.snap(0.0f);
                        audio.play("move");
                        break;
                    case NavAction::Start:
                    case NavAction::SearchCombo:
                        audio.play("select");
                        settings.buildCategories(cfg, audio);
                        settings.anim.open();
                        state = ScreenState::Settings;
                        break;
                    case NavAction::A:
                        if (home.dockIdx == 4) {
                            audio.play("select");
                            settings.buildCategories(cfg, audio);
                            settings.anim.open();
                            state = ScreenState::Settings;
                        } else if (home.dockIdx == 5) {
                            audio.play("select");
                            home.editMode = !home.editMode;
                        } else if (home.dockIdx == 2) {
                            audio.play("select");
                            home.filter = HomeFilter::Emulators;
                            home.dockIdx = -1;
                            home.selectedIdx = 0;
                            home.scrollY.snap(0.0f);
                        } else if (home.dockIdx == 1) {
                            audio.play("select");
                            home.filter = HomeFilter::Games;
                            home.dockIdx = -1;
                            home.selectedIdx = 0;
                            home.scrollY.snap(0.0f);
                        } else if (home.dockIdx == 0) {
                            audio.play("select");
                            home.filter = HomeFilter::All;
                            home.dockIdx = -1;
                            home.selectedIdx = 0;
                            home.scrollY.snap(0.0f);
                        } else if (home.dockIdx == -1 && home.selectedIdx < count) {
                            const auto& chosen = visible[home.selectedIdx];
                            if (chosen.kind == ItemKind::StoreApp) {
                                audio.play("select");
                                store.anim.open();
                                state = ScreenState::Store;
                            } else if (chosen.kind == ItemKind::PortsHub) {
                                audio.play("select");
                                home.filter = HomeFilter::Games;
                                home.selectedIdx = 0;
                                home.scrollY.snap(0.0f);
                            } else if (chosen.kind == ItemKind::EmulatorSystem) {
                                audio.play("select");
                                currentEmuTitle = chosen.title;
                                currentRoms = EmulatorManager::scanSystemRoms(cfg.romsRoot, chosen.systemId, assetsRoot);
                                home.selectedIdx = 0;
                                home.scrollY.snap(0.0f);
                                emuPopup.open();
                                state = ScreenState::EmulatorGames;
                            } else if (!chosen.launchCmd.empty()) {
                                audio.play("open");
                                audio.pauseBgm();
                                pendingLaunchCmd = chosen.launchCmd;
                                pendingIsRom = false;
                                tintFadeAlpha = 0.0f;
                                state = ScreenState::LaunchingFadeOut;
                            } else {
                                audio.play("error");
                            }
                        }
                        break;
                    case NavAction::B:
                        if (home.editMode) {
                            home.editMode = false;
                            audio.play("back");
                        } else if (home.dockIdx != -1) {
                            home.dockIdx = -1;
                            audio.play("back");
                        }
                        break;
                    default: break;
                }
            }
        }

        // Update animations & state transitions
        if (state == ScreenState::BootIntro) {
            bootTimer += dt;
            if (bootTimer >= 2.6f) {
                state = ScreenState::Home;
                audio.startBgm();
            }
        } else if (state == ScreenState::LaunchingFadeOut) {
            tintFadeAlpha = clamp01(tintFadeAlpha + dt * 3.5f);
            if (tintFadeAlpha >= 1.0f) {
                // Release DRM/Video, Audio, and Evdev so child Port/Emulator owns hardware cleanly
                input.shutdown();
                audio.shutdown();
                GlassCache::clear();
                texCache.clear();
                SDL_DestroyRenderer(renderer);
                SDL_DestroyWindow(window);
                SDL_QuitSubSystem(SDL_INIT_VIDEO | SDL_INIT_AUDIO);

                if (pendingIsRom) EmulatorManager::launchRom(pendingLaunchCmd);
                else PortManager::launchPort(pendingLaunchCmd);
                pendingLaunchCmd.clear();

                // Restore Madora UI display, audio, and input
                SDL_InitSubSystem(SDL_INIT_VIDEO | SDL_INIT_AUDIO);
                createWindowAndRenderer();
                audio.init(assetsRoot);
                audio.setMasterVolume(cfg.systemVolume);
                audio.setBgmEnabled(cfg.bgmEnabled);
                audio.setSfxEnabled(cfg.uiSoundsEnabled);
                audio.resumeBgm();
                input.init();
                input.swapAB = cfg.swapAB;

                lastTick = SDL_GetPerformanceCounter();
                state = ScreenState::ReturningFadeIn;
            }
        } else if (state == ScreenState::ReturningFadeIn) {
            tintFadeAlpha = clamp01(tintFadeAlpha - dt * 3.0f);
            if (tintFadeAlpha <= 0.0f) {
                state = pendingIsRom ? ScreenState::EmulatorGames : ScreenState::Home;
            }
        } else if (state == ScreenState::PowerOffFadeOut || state == ScreenState::RebootFadeOut) {
            powerFadeAlpha = clamp01(powerFadeAlpha + dt * 1.4f);
            if (powerFadeAlpha >= 1.0f) {
                running = false;
                if (state == ScreenState::RebootFadeOut) SystemBackend::rebootSystem();
                else SystemBackend::shutdownSystem();
            }
        }

        int activeCount = (state == ScreenState::EmulatorGames)
            ? static_cast<int>(currentRoms.size())
            : static_cast<int>(allItems.size());
        home.update(dt, activeCount);
        emuPopup.update(dt);
        settings.anim.update(dt);
        store.anim.update(dt);
        keyboard.anim.update(dt);

        // Render
        if (state == ScreenState::BootIntro) {
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
            SDL_RenderClear(renderer);

            float fadeIn  = clamp01(bootTimer / 0.55f);
            float scale   = 0.88f + 0.12f * easeOutBack(std::min(1.0f, bootTimer / 0.85f));
            float fadeOut = (bootTimer > 2.0f) ? clamp01((bootTimer - 2.0f) / 0.6f) : 0.0f;

            SDL_Texture* wm = texCache.get(renderer, assetsRoot + "/icons/madora_wordmark.png");
            if (wm) {
                int w = static_cast<int>(250 * scale);
                int h = static_cast<int>(38 * scale);
                SDL_SetTextureAlphaMod(wm, static_cast<Uint8>(255 * easeOutCubic(fadeIn)));
                SDL_Rect dst{320 - w / 2, 240 - h / 2, w, h};
                SDL_RenderCopy(renderer, wm, nullptr, &dst);
            } else {
                drawText(renderer, fontLg, "madora", 320, 240, theme.textPrimary, true, true, fadeIn);
            }

            if (fadeOut > 0.0f) {
                fillRoundedRect(renderer, 0, 0, 640, 480, 0, theme.bgTop, fadeOut);
            }
        } else {
            GlassCache::drawBackdrop(renderer, theme);
            home.render(renderer, texCache, fontLg, fontMd, fontSm, theme, allItems, assetsRoot);

            if (state == ScreenState::EmulatorGames || emuPopup.active) {
                float a = emuPopup.active ? emuPopup.alpha() : 1.0f;
                fillRoundedRect(renderer, 0, 0, 640, 480, 0, theme.bgTop, a);
                GlassCache::drawBackdrop(renderer, theme);
                drawText(renderer, fontLg, currentEmuTitle, 32, 58, theme.textPrimary, false, false, a);
                drawText(renderer, fontSm, "Press B to go back", 480, 66, theme.textMuted, false, false, a);
                home.renderAndroidGrid(renderer, texCache, fontMd, fontSm, theme, currentRoms, 102, 356);
            }

            home.renderTopBar(renderer, texCache, fontLg, fontSm, theme, assetsRoot,
                              SystemBackend::getClockString(cfg.clock24h), batteryPct, wifiConnected);

            if (settings.anim.active) {
                settings.render(renderer, fontLg, fontMd, fontSm, theme);
                home.renderTopBar(renderer, texCache, fontLg, fontSm, theme, assetsRoot,
                                  SystemBackend::getClockString(cfg.clock24h), batteryPct, wifiConnected, settings.anim.alpha());
            }
            if (store.anim.active) {
                store.render(renderer, texCache, fontLg, fontMd, fontSm, theme);
                home.renderTopBar(renderer, texCache, fontLg, fontSm, theme, assetsRoot,
                                  SystemBackend::getClockString(cfg.clock24h), batteryPct, wifiConnected, store.anim.alpha());
            }
            if (keyboard.anim.active) {
                keyboard.render(renderer, fontMd, fontSm, theme);
            }

            if (cfg.showFps && dt > 0.0f) {
                int fps = static_cast<int>(1.0f / dt);
                drawText(renderer, fontSm, std::to_string(fps) + " FPS", 564, 458, theme.textMuted);
            }

            if (state == ScreenState::LaunchingFadeOut || state == ScreenState::ReturningFadeIn) {
                fillRoundedRect(renderer, 0, 0, 640, 480, 0, theme.tintOverlay, tintFadeAlpha);
            }

            if (state == ScreenState::PowerOffFadeOut || state == ScreenState::RebootFadeOut) {
                float p = easeOutCubic(powerFadeAlpha);
                fillRoundedRect(renderer, 0, 0, 640, 480, 0, {16, 20, 28, 255}, p);
                GlassCache::drawGlass(renderer, 180, 188, 280, 104, 24, false, theme, 1.0f - p * 0.4f);
                drawText(renderer, fontMd,
                         state == ScreenState::RebootFadeOut ? "Restarting Madora..." : "Shutting down...",
                         320, 240, theme.textPrimary, true, true, 1.0f - p * 0.3f);
            }
        }

        SDL_RenderPresent(renderer);
    }

    input.shutdown();
    GlassCache::clear();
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
