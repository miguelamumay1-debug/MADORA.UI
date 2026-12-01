#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_mixer.h>
#include <vector>
#include <string>
#include <filesystem>
#include <fstream>
#include <algorithm>
#include <unordered_map>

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
#include "ui/FileBrowserView.hpp"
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

static void loadConfig(MadoraConfig& cfg, const std::string& path) {
    std::ifstream f(path);
    if (!f.is_open()) return;
    std::string line;
    while (std::getline(f, line)) {
        auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string k = line.substr(0, eq);
        std::string v = line.substr(eq + 1);
        try {
            if (k == "darkMode") cfg.darkMode = (v == "1");
            else if (k == "accentIdx") cfg.accentIdx = std::max(0, std::min(4, std::stoi(v)));
            else if (k == "bgStyleIdx") cfg.bgStyleIdx = std::max(0, std::min(3, std::stoi(v)));
            else if (k == "wallpaper") cfg.wallpaperPath = v;
            else if (k == "iconSize") cfg.iconSize = std::max(0, std::min(2, std::stoi(v)));
            else if (k == "volume") cfg.systemVolume = std::max(0, std::min(100, std::stoi(v)));
            else if (k == "bgm") cfg.bgmEnabled = (v == "1");
            else if (k == "sfx") cfg.uiSoundsEnabled = (v == "1");
            else if (k == "clock24") cfg.clock24h = (v == "1");
            else if (k == "swapAB") cfg.swapAB = (v == "1");
            else if (k == "pinned" && !v.empty()) cfg.pinnedIds.push_back(v);
            else if (k == "order" && !v.empty()) cfg.homeOrder.push_back(v);
        } catch (...) {}
    }
}

static void saveConfig(const MadoraConfig& cfg, const std::string& path) {
    std::ofstream f(path);
    if (!f.is_open()) return;
    f << "darkMode=" << (cfg.darkMode ? 1 : 0) << "\n";
    f << "accentIdx=" << cfg.accentIdx << "\n";
    f << "bgStyleIdx=" << cfg.bgStyleIdx << "\n";
    f << "wallpaper=" << cfg.wallpaperPath << "\n";
    f << "iconSize=" << cfg.iconSize << "\n";
    f << "volume=" << cfg.systemVolume << "\n";
    f << "bgm=" << (cfg.bgmEnabled ? 1 : 0) << "\n";
    f << "sfx=" << (cfg.uiSoundsEnabled ? 1 : 0) << "\n";
    f << "clock24=" << (cfg.clock24h ? 1 : 0) << "\n";
    f << "swapAB=" << (cfg.swapAB ? 1 : 0) << "\n";
    for (const auto& id : cfg.pinnedIds) f << "pinned=" << id << "\n";
    for (const auto& id : cfg.homeOrder) f << "order=" << id << "\n";
}

static std::string findPortMasterScript() {
    const char* paths[] = {
        "/opt/system/Tools/PortMaster/PortMaster.sh",
        "/opt/tools/PortMaster/PortMaster.sh",
        "/roms/ports/PortMaster.sh",
        "/roms2/ports/PortMaster.sh"
    };
    for (const char* p : paths) {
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
    std::string cfgPath = fs::exists("/opt/madora") ? "/opt/madora/madora.cfg" : "./madora.cfg";
    loadConfig(cfg, cfgPath);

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
    audio.setBgmEnabled(cfg.bgmEnabled);
    audio.setSfxEnabled(cfg.uiSoundsEnabled);
    audio.play("startup");

    InputManager input;
    input.init();
    input.swapAB = cfg.swapAB;

    ThemeColors theme = ThemeColors::fromConfig(cfg.darkMode, cfg.accentIdx, cfg.bgStyleIdx);
    TextureCache texCache;
    HomeView home;
    home.initAnims();
    home.iconSizeMode = cfg.iconSize;
    SettingsView settings;
    StoreView store;
    store.loadCatalog(assetsRoot);
    FileBrowserView filesView;
    KeyboardModal keyboard;

    std::vector<AppItem> allItems;
    std::vector<AppItem> currentRoms;
    std::string currentEmuTitle;
    PopupTransition emuPopup;

    auto rebuildItems = [&]() {
        allItems.clear();
        std::string aroaSh = PortManager::findAroaScript(cfg.portsDirectory);
        std::string pmSh = findPortMasterScript();
        allItems.push_back({"store", "Madora Store", "Download Ports & Apps", assetsRoot + "/icons/glyph_store.png", "", "", "", ItemKind::StoreApp, 1, 1, true});
        allItems.push_back({"ports_hub", "PortMaster", "Open PortMaster", assetsRoot + "/icons/glyph_ports.png", "", pmSh, "", ItemKind::PortsHub, 1, 1, true});
        allItems.push_back({"music_player", "Music (ArOa)", "ArOa Player", assetsRoot + "/icons/glyph_music.png", "", aroaSh, "", ItemKind::SystemApp, 1, 1, true});

        for (auto& p : PortManager::scanPorts(cfg.portsDirectory, assetsRoot)) {
            if (p.id != "portmaster_client") allItems.push_back(p);
        }

        auto emus = EmulatorManager::scanInstalledEmulators(cfg.romsRoot, assetsRoot);
        for (auto& emu : emus) {
            allItems.push_back(emu);
            if (!cfg.pinnedIds.empty()) {
                auto roms = EmulatorManager::scanSystemRoms(cfg.romsRoot, emu.systemId, assetsRoot);
                for (auto& r : roms) {
                    if (std::find(cfg.pinnedIds.begin(), cfg.pinnedIds.end(), r.id) != cfg.pinnedIds.end()) {
                        r.kind = ItemKind::PortGame;
                        allItems.push_back(r);
                    }
                }
            }
        }
        for (auto& w : PortManager::scanCustomWidgets(cfg.widgetsDirectory)) {
            allItems.push_back(w);
        }

        // Apply saved custom Home order if present
        if (!cfg.homeOrder.empty()) {
            std::unordered_map<std::string, int> rank;
            for (int i = 0; i < (int)cfg.homeOrder.size(); ++i) rank[cfg.homeOrder[i]] = i;
            std::stable_sort(allItems.begin(), allItems.end(), [&](const AppItem& a, const AppItem& b) {
                int ra = rank.count(a.id) ? rank[a.id] : 9999;
                int rb = rank.count(b.id) ? rank[b.id] : 9999;
                return ra < rb;
            });
        }
    };
    rebuildItems();

    bool running = true;
    ScreenState state = ScreenState::BootIntro;
    float bootTimer = 0.0f;
    float tintFadeAlpha = 0.0f;
    float powerFadeAlpha = 0.0f;
    float volHudTimer = 0.0f;
    AnimValue volHudFill;
    volHudFill.snap(cfg.systemVolume / 100.0f);
    volHudFill.speed = 16.0f;
    float toastTimer = 0.0f;
    std::string toastMsg;
    std::string pendingLaunchCmd;
    bool pendingIsRom = false;

    auto showToast = [&](const std::string& msg) {
        toastMsg = msg;
        toastTimer = 1.8f;
    };

    auto persistOrder = [&]() {
        cfg.homeOrder.clear();
        for (const auto& it : allItems) cfg.homeOrder.push_back(it.id);
        saveConfig(cfg, cfgPath);
    };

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
        home.grabIdx = -1;
        home.dockIdx = -1;
    };
    settings.onSwapABChanged = [&](bool swapped) {
        input.swapAB = swapped;
        saveConfig(cfg, cfgPath);
    };
    settings.onAppearanceChanged = [&]() {
        theme = ThemeColors::fromConfig(cfg.darkMode, cfg.accentIdx, cfg.bgStyleIdx);
        GlassCache::clear();
        saveConfig(cfg, cfgPath);
    };
    settings.onIconSizeChanged = [&](int sz) {
        home.iconSizeMode = sz;
        home.scrollY.snap(0.0f);
        saveConfig(cfg, cfgPath);
    };
    settings.onRefreshPorts = [&]() {
        rebuildItems();
        showToast("Ports & Covers reloaded!");
    };
    settings.onLaunchPortMaster = [&]() {
        std::string pm = findPortMasterScript();
        if (!pm.empty()) {
            settings.anim.close();
            audio.play("open");
            audio.pauseBgm();
            pendingLaunchCmd = pm;
            pendingIsRom = false;
            tintFadeAlpha = 0.0f;
            state = ScreenState::LaunchingFadeOut;
        } else {
            audio.play("error");
            showToast("PortMaster.sh not found");
        }
    };
    settings.onLaunchTool = [&](const std::string& toolPath) {
        settings.anim.close();
        audio.play("open");
        audio.pauseBgm();
        pendingLaunchCmd = toolPath;
        pendingIsRom = false;
        tintFadeAlpha = 0.0f;
        state = ScreenState::LaunchingFadeOut;
    };
    settings.onQuitApp = [&]() {
        saveConfig(cfg, cfgPath);
        running = false;
    };
    settings.onRebootAnim = [&]() {
        saveConfig(cfg, cfgPath);
        settings.anim.close();
        audio.pauseBgm();
        audio.play("back");
        powerFadeAlpha = 0.0f;
        state = ScreenState::RebootFadeOut;
    };
    settings.onShutdownAnim = [&]() {
        saveConfig(cfg, cfgPath);
        settings.anim.close();
        audio.pauseBgm();
        audio.play("back");
        powerFadeAlpha = 0.0f;
        state = ScreenState::PowerOffFadeOut;
    };

    filesView.onRunScript = [&](const std::string& sh) {
        filesView.anim.close();
        audio.pauseBgm();
        pendingLaunchCmd = sh;
        pendingIsRom = false;
        tintFadeAlpha = 0.0f;
        state = ScreenState::LaunchingFadeOut;
    };
    filesView.onSetWallpaper = [&](const std::string& img) {
        cfg.wallpaperPath = img;
        saveConfig(cfg, cfgPath);
        showToast("Wallpaper applied!");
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
            if (act == NavAction::VolUp || act == NavAction::VolDown) {
                cfg.systemVolume = std::max(0, std::min(100, cfg.systemVolume + (act == NavAction::VolUp ? 5 : -5)));
                audio.setMasterVolume(cfg.systemVolume);
                SystemBackend::setSystemVolume(cfg.systemVolume);
                volHudFill.target = cfg.systemVolume / 100.0f;
                volHudTimer = 1.6f;
                audio.play("move");
                saveConfig(cfg, cfgPath);
                continue;
            }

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
                } else if (state == ScreenState::Files && filesView.anim.active) {
                    filesView.anim.close();
                    state = ScreenState::Home;
                } else if (state == ScreenState::Settings && settings.anim.active) {
                    settings.anim.close();
                    state = ScreenState::Home;
                } else if (state == ScreenState::Store && store.anim.active) {
                    store.anim.close();
                    state = ScreenState::Home;
                } else {
                    saveConfig(cfg, cfgPath);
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
            if (state == ScreenState::Files && filesView.anim.active) {
                if (!filesView.handleAction(act, audio)) {
                    state = ScreenState::Home;
                }
                continue;
            }
            if (state == ScreenState::Settings && settings.anim.active) {
                if (!settings.handleAction(act, audio)) {
                    saveConfig(cfg, cfgPath);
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
                int cols = home.colsCount();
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
                        if (home.selectedIdx + cols < count) {
                            home.selectedIdx += cols;
                            home.ensureVisible(home.selectedIdx);
                            audio.play("move");
                        }
                        break;
                    case NavAction::Up:
                        if (home.selectedIdx - cols >= 0) {
                            home.selectedIdx -= cols;
                            home.ensureVisible(home.selectedIdx);
                            audio.play("move");
                        }
                        break;
                    case NavAction::Y:
                        if (count > 0 && home.selectedIdx < count) {
                            const std::string& rid = currentRoms[home.selectedIdx].id;
                            auto it = std::find(cfg.pinnedIds.begin(), cfg.pinnedIds.end(), rid);
                            if (it == cfg.pinnedIds.end()) {
                                cfg.pinnedIds.push_back(rid);
                                showToast("Pinned to Home: " + currentRoms[home.selectedIdx].title);
                            } else {
                                cfg.pinnedIds.erase(it);
                                showToast("Unpinned from Home");
                            }
                            saveConfig(cfg, cfgPath);
                            rebuildItems();
                            audio.play("select");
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
                int cols = home.colsCount();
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
                            if (home.selectedIdx + cols < count) {
                                home.selectedIdx += cols;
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
                        } else if (home.selectedIdx - cols >= 0) {
                            home.selectedIdx -= cols;
                            home.ensureVisible(home.selectedIdx);
                        }
                        audio.play("move");
                        break;
                    case NavAction::L1:
                        if (home.editMode) {
                            cfg.iconSize = (cfg.iconSize + 2) % 3;
                            home.iconSizeMode = cfg.iconSize;
                            home.scrollY.snap(0.0f);
                            saveConfig(cfg, cfgPath);
                            const char* szN[] = {"Small (5 cols)", "Normal (4 cols)", "Large (3 cols)"};
                            showToast(std::string("Icon Size: ") + szN[cfg.iconSize]);
                        } else {
                            home.filter = static_cast<HomeFilter>((static_cast<int>(home.filter) + 2) % 3);
                            home.selectedIdx = 0;
                            home.scrollY.snap(0.0f);
                        }
                        audio.play("move");
                        break;
                    case NavAction::R1:
                        if (home.editMode) {
                            cfg.iconSize = (cfg.iconSize + 1) % 3;
                            home.iconSizeMode = cfg.iconSize;
                            home.scrollY.snap(0.0f);
                            saveConfig(cfg, cfgPath);
                            const char* szN[] = {"Small (5 cols)", "Normal (4 cols)", "Large (3 cols)"};
                            showToast(std::string("Icon Size: ") + szN[cfg.iconSize]);
                        } else {
                            home.filter = static_cast<HomeFilter>((static_cast<int>(home.filter) + 1) % 3);
                            home.selectedIdx = 0;
                            home.scrollY.snap(0.0f);
                        }
                        audio.play("move");
                        break;
                    case NavAction::Start:
                    case NavAction::SearchCombo:
                        audio.play("select");
                        settings.buildCategories(cfg, audio);
                        settings.anim.open();
                        state = ScreenState::Settings;
                        break;
                    case NavAction::Y:
                        if (home.dockIdx == -1 && home.selectedIdx < count) {
                            const auto& chosen = visible[home.selectedIdx];
                            auto it = std::find(cfg.pinnedIds.begin(), cfg.pinnedIds.end(), chosen.id);
                            if (it != cfg.pinnedIds.end()) {
                                cfg.pinnedIds.erase(it);
                                saveConfig(cfg, cfgPath);
                                rebuildItems();
                                showToast("Unpinned from Home");
                                audio.play("back");
                            }
                        }
                        break;
                    case NavAction::A:
                        if (home.editMode && home.dockIdx == -1 && home.selectedIdx < count) {
                            if (home.grabIdx == -1) {
                                home.grabIdx = home.selectedIdx;
                                showToast("Move to target & press A to swap");
                                audio.play("select");
                            } else {
                                if (home.grabIdx != home.selectedIdx) {
                                    std::string idA = visible[home.grabIdx].id;
                                    std::string idB = visible[home.selectedIdx].id;
                                    auto itA = std::find_if(allItems.begin(), allItems.end(), [&](const AppItem& x) { return x.id == idA; });
                                    auto itB = std::find_if(allItems.begin(), allItems.end(), [&](const AppItem& x) { return x.id == idB; });
                                    if (itA != allItems.end() && itB != allItems.end()) {
                                        std::iter_swap(itA, itB);
                                        persistOrder();
                                    }
                                }
                                home.grabIdx = -1;
                                showToast("Order saved!");
                                audio.play("select");
                            }
                        } else if (home.dockIdx == 4) {
                            audio.play("select");
                            settings.buildCategories(cfg, audio);
                            settings.anim.open();
                            state = ScreenState::Settings;
                        } else if (home.dockIdx == 3) {
                            audio.play("select");
                            filesView.open(cfg.romsRoot);
                            state = ScreenState::Files;
                        } else if (home.dockIdx == 5) {
                            audio.play("select");
                            home.editMode = !home.editMode;
                            home.grabIdx = -1;
                        } else if (home.dockIdx == 2) {
                            audio.play("select");
                            home.filter = HomeFilter::Emulators;
                            home.dockIdx = -1;
                            home.selectedIdx = 0;
                            home.scrollY.snap(0.0f);
                        } else if (home.dockIdx == 1) {
                            audio.play("select");
                            home.filter = HomeFilter::Ports;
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
                                if (!chosen.launchCmd.empty()) {
                                    audio.play("open");
                                    audio.pauseBgm();
                                    pendingLaunchCmd = chosen.launchCmd;
                                    pendingIsRom = false;
                                    tintFadeAlpha = 0.0f;
                                    state = ScreenState::LaunchingFadeOut;
                                } else {
                                    audio.play("select");
                                    home.filter = HomeFilter::Ports;
                                    home.selectedIdx = 0;
                                    home.scrollY.snap(0.0f);
                                    showToast("PortMaster.sh not found; showing Ports");
                                }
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
                                pendingIsRom = (chosen.id.rfind("rom_", 0) == 0);
                                tintFadeAlpha = 0.0f;
                                state = ScreenState::LaunchingFadeOut;
                            } else {
                                audio.play("error");
                                showToast("Not installed yet");
                            }
                        }
                        break;
                    case NavAction::B:
                        if (home.editMode) {
                            home.editMode = false;
                            home.grabIdx = -1;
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

        if (volHudTimer > 0.0f) volHudTimer = std::max(0.0f, volHudTimer - dt);
        if (toastTimer > 0.0f) toastTimer = std::max(0.0f, toastTimer - dt);
        volHudFill.update(dt);

        if (state == ScreenState::BootIntro) {
            bootTimer += dt;
            if (bootTimer >= 2.6f) {
                state = ScreenState::Home;
                audio.startBgm();
            }
        } else if (state == ScreenState::LaunchingFadeOut) {
            tintFadeAlpha = clamp01(tintFadeAlpha + dt * 3.5f);
            if (tintFadeAlpha >= 1.0f) {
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

                SDL_InitSubSystem(SDL_INIT_VIDEO | SDL_INIT_AUDIO);
                createWindowAndRenderer();
                audio.init(assetsRoot);
                audio.setMasterVolume(cfg.systemVolume);
                audio.setBgmEnabled(cfg.bgmEnabled);
                audio.setSfxEnabled(cfg.uiSoundsEnabled);
                audio.resumeBgm();
                input.init();
                input.swapAB = cfg.swapAB;

                // Automatically rescan newly installed PortMaster ports & covers!
                rebuildItems();
                lastTick = SDL_GetPerformanceCounter();
                state = ScreenState::ReturningFadeIn;
            }
        } else if (state == ScreenState::ReturningFadeIn) {
            tintFadeAlpha = clamp01(tintFadeAlpha - dt * 3.0f);
            if (tintFadeAlpha <= 0.0f) {
                state = (emuPopup.active) ? ScreenState::EmulatorGames : ScreenState::Home;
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
        filesView.anim.update(dt);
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
            SDL_Texture* wpTex = cfg.wallpaperPath.empty() ? nullptr : texCache.get(renderer, cfg.wallpaperPath);
            GlassCache::drawBackdrop(renderer, theme, wpTex);
            home.render(renderer, texCache, fontLg, fontMd, fontSm, theme, allItems, assetsRoot);

            if (state == ScreenState::EmulatorGames || emuPopup.active) {
                float a = emuPopup.active ? emuPopup.alpha() : 1.0f;
                fillRoundedRect(renderer, 0, 0, 640, 480, 0, theme.bgTop, a);
                GlassCache::drawBackdrop(renderer, theme, wpTex);
                drawText(renderer, fontLg, currentEmuTitle, 32, 58, theme.textPrimary, false, false, a);
                drawText(renderer, fontSm, "Y: Pin to Home   ·   B: Back", 410, 66, theme.textMuted, false, false, a);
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
            if (filesView.anim.active) {
                filesView.render(renderer, fontLg, fontMd, fontSm, theme);
                home.renderTopBar(renderer, texCache, fontLg, fontSm, theme, assetsRoot,
                                  SystemBackend::getClockString(cfg.clock24h), batteryPct, wifiConnected, filesView.anim.alpha());
            }
            if (keyboard.anim.active) {
                keyboard.render(renderer, fontMd, fontSm, theme);
            }

            if (volHudTimer > 0.0f) {
                float va = clamp01(volHudTimer * 3.0f);
                GlassCache::drawGlass(renderer, 200, 56, 240, 42, 21, true, theme, va);
                drawText(renderer, fontSm, "Vol " + std::to_string(cfg.systemVolume) + "%", 218, 69, theme.textPrimary, false, false, va);
                fillRoundedRect(renderer, 286, 73, 136, 8, 4, theme.cardBorder, va);
                int vw = std::max(4, static_cast<int>(136 * volHudFill.current));
                fillRoundedRect(renderer, 286, 73, vw, 8, 4, theme.focusBorder, va);
            }

            if (toastTimer > 0.0f && !toastMsg.empty()) {
                float ta = clamp01(toastTimer * 2.5f);
                GlassCache::drawGlass(renderer, 160, 360, 320, 36, 18, true, theme, ta);
                drawText(renderer, fontSm, toastMsg, 320, 378, theme.textPrimary, true, true, ta);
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

    saveConfig(cfg, cfgPath);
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
