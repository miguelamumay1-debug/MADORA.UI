#pragma once
#include "DrawUtils.hpp"
#include "Animations.hpp"
#include "../core/Types.hpp"
#include "../core/AudioManager.hpp"
#include "../core/SystemBackend.hpp"
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <vector>
#include <string>
#include <functional>

namespace madora {

class SettingsView {
public:
    PopupTransition anim;
    std::vector<SettingCategory> categories;
    int selectedCat = 0;
    int selectedOpt = 0;
    bool inOptionsPane = false;
    std::string searchQuery;
    std::vector<WifiNetwork> wifiList;
    bool wifiModalOpen = false;
    int selectedWifi = 0;

    std::function<void()> onOpenSearch;
    std::function<void(const std::string& ssid)> onConnectWifiPrompt;
    std::function<void()> onOpenEditHome;
    std::function<void()> onRefreshPorts;
    std::function<void()> onQuitApp;

    void buildCategories(MadoraConfig& cfg, AudioManager& audio) {
        categories.clear();

        // 1. UI SETTINGS (EmulationStation equivalent)
        SettingCategory ui{"ui", "UI Settings", "Theme, transitions, FPS & Home layout", {}};
        ui.options.push_back({"accent", "Theme Accent", "Glass border & tint color", SettingType::Cycle, false, 0, 0, 0,
            {"Sky Blue", "Mint", "Lavender", "Peach"}, "", [&cfg]() {
                // Handled by cycle
                (void)cfg;
            }});
        ui.options.push_back({"trans", "Transition Style", "Popup & fade animations", SettingType::Cycle, false, 0, 0, 0,
            {"Slide+Fade", "Tinted Pop", "Instant"}, "", nullptr});
        ui.options.push_back({"fps", "Show Framerate (60 FPS)", "Display live FPS overlay", SettingType::Toggle, cfg.showFps, 0, 0, 0, {}, "",
            [&cfg, this]() { cfg.showFps = categories[0].options[2].boolVal; }});
        ui.options.push_back({"help", "On-Screen Help", "Show button hints", SettingType::Toggle, cfg.onScreenHelp, 0, 0, 0, {}, "",
            [&cfg, this]() { cfg.onScreenHelp = categories[0].options[3].boolVal; }});
        ui.options.push_back({"clock24", "24-Hour Clock", "Top bar clock format", SettingType::Toggle, cfg.clock24h, 0, 0, 0, {}, "",
            [&cfg, this]() { cfg.clock24h = categories[0].options[4].boolVal; }});
        ui.options.push_back({"edithome", "Edit Home & Widgets", "Customize Home grid & user images", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onOpenEditHome) onOpenEditHome(); }});
        categories.push_back(ui);

        // 2. SOUND SETTINGS (EmulationStation equivalent)
        SettingCategory snd{"sound", "Sound Settings", "Volume, BGM & UI sound effects", {}};
        snd.options.push_back({"vol", "System Volume", "Master output level", SettingType::Slider, false, cfg.systemVolume, 0, 100, {}, "",
            [&cfg, &audio, this]() {
                cfg.systemVolume = categories[1].options[0].intVal;
                audio.setMasterVolume(cfg.systemVolume);
                SystemBackend::setSystemVolume(cfg.systemVolume);
            }});
        snd.options.push_back({"bgm", "Frontend Music", "Play ambient BGM in menus", SettingType::Toggle, cfg.bgmEnabled, 0, 0, 0, {}, "",
            [&cfg, &audio, this]() {
                cfg.bgmEnabled = categories[1].options[1].boolVal;
                audio.setBgmEnabled(cfg.bgmEnabled);
            }});
        snd.options.push_back({"sfx", "UI Sound Effects", "Navigation & pop-up chimes", SettingType::Toggle, cfg.uiSoundsEnabled, 0, 0, 0, {}, "",
            [&cfg, &audio, this]() {
                cfg.uiSoundsEnabled = categories[1].options[2].boolVal;
                audio.setSfxEnabled(cfg.uiSoundsEnabled);
            }});
        snd.options.push_back({"out", "Audio Output Device", "Speaker / Headphones / Auto", SettingType::Cycle, false, 0, 0, 0,
            {"Auto", "Speaker", "Headphones"}, "", nullptr});
        categories.push_back(snd);

        // 3. NETWORK SETTINGS (EmulationStation equivalent)
        SettingCategory net{"network", "Network Settings", "Wi-Fi scan, SSID & IP status", {}};
        net.options.push_back({"wifi_en", "Enable Wi-Fi", "Toggle wireless radio", SettingType::Toggle, cfg.wifiEnabled, 0, 0, 0, {}, "",
            [&cfg, this]() {
                cfg.wifiEnabled = categories[2].options[0].boolVal;
                SystemBackend::setWifiEnabled(cfg.wifiEnabled);
            }});
        net.options.push_back({"wifi_scan", "Scan & Connect Wi-Fi", "Choose SSID & enter password", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() {
                wifiList = SystemBackend::scanWifi();
                selectedWifi = 0;
                wifiModalOpen = true;
            }});
        net.options.push_back({"ip", "IP Address", "Current local network IP", SettingType::Info, false, 0, 0, 0, {}, SystemBackend::getIpAddress(), nullptr});
        categories.push_back(net);

        // 4. SYSTEM SETTINGS (EmulationStation equivalent)
        SettingCategory sys{"system", "System Settings", "Hardware, storage, language & info", {}};
        sys.options.push_back({"lang", "Language", "Interface language", SettingType::Cycle, false, 0, 0, 0,
            {"Español", "English"}, "", nullptr});
        sys.options.push_back({"swapab", "Swap A / B Buttons", "Nintendo vs Xbox layout", SettingType::Toggle, cfg.swapAB, 0, 0, 0, {}, "",
            [&cfg, this]() { cfg.swapAB = categories[3].options[1].boolVal; }});
        sys.options.push_back({"storage", "Storage Free", "Available space on /roms", SettingType::Info, false, 0, 0, 0, {}, SystemBackend::getStorageFree(cfg.portsDirectory), nullptr});
        sys.options.push_back({"temp", "CPU Temperature", "RK3326 thermal sensor", SettingType::Info, false, 0, 0, 0, {}, SystemBackend::getCpuTemp(), nullptr});
        sys.options.push_back({"ver", "Madora OS Version", "dArkOS + RK3326 (60 FPS)", SettingType::Info, false, 0, 0, 0, {}, "Madora 1.0 (Port-First)", nullptr});
        categories.push_back(sys);

        // 5. PORTMASTER & STORE
        SettingCategory pm{"portmaster", "PortMaster & Store", "Ports directory & repository", {}};
        pm.options.push_back({"pm_rescan", "Rescan Ports Folder", "Reload /roms/ports/*.sh", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onRefreshPorts) onRefreshPorts(); }});
        pm.options.push_back({"pm_dir", "Ports Path", "Active PortMaster folder", SettingType::Info, false, 0, 0, 0, {}, cfg.portsDirectory, nullptr});
        pm.options.push_back({"wid_dir", "Widgets Folder", "User custom Home images", SettingType::Info, false, 0, 0, 0, {}, cfg.widgetsDirectory, nullptr});
        categories.push_back(pm);

        // 6. QUIT (EmulationStation equivalent)
        SettingCategory quit{"quit", "Power & Quit", "Restart UI, reboot or shutdown", {}};
        quit.options.push_back({"restart_ui", "Restart Madora UI", "Reload frontend cleanly", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onQuitApp) onQuitApp(); }});
        quit.options.push_back({"reboot", "Restart System", "Reboot handheld", SettingType::Action, false, 0, 0, 0, {}, "",
            []() { SystemBackend::rebootSystem(); }});
        quit.options.push_back({"poweroff", "Shutdown System", "Power off safely", SettingType::Action, false, 0, 0, 0, {}, "",
            []() { SystemBackend::shutdownSystem(); }});
        categories.push_back(quit);
    }

    bool handleInput(const SDL_Event& e, AudioManager& audio) {
        if (!anim.active || anim.closing) return false;
        if (e.type != SDL_KEYDOWN) return false;

        if (wifiModalOpen) {
            switch (e.key.keysym.sym) {
                case SDLK_UP:
                    if (!wifiList.empty()) selectedWifi = (selectedWifi - 1 + (int)wifiList.size()) % (int)wifiList.size();
                    audio.play("move");
                    return true;
                case SDLK_DOWN:
                    if (!wifiList.empty()) selectedWifi = (selectedWifi + 1) % (int)wifiList.size();
                    audio.play("move");
                    return true;
                case SDLK_RETURN:
                case SDLK_z:
                    if (!wifiList.empty() && onConnectWifiPrompt) {
                        audio.play("select");
                        wifiModalOpen = false;
                        onConnectWifiPrompt(wifiList[selectedWifi].ssid);
                    }
                    return true;
                case SDLK_ESCAPE:
                case SDLK_x:
                    audio.play("back");
                    wifiModalOpen = false;
                    return true;
                default: return true;
            }
        }

        switch (e.key.keysym.sym) {
            case SDLK_f: // FN+X / Search shortcut
                audio.play("select");
                if (onOpenSearch) onOpenSearch();
                return true;
            case SDLK_UP:
                if (!inOptionsPane) {
                    selectedCat = (selectedCat - 1 + (int)categories.size()) % (int)categories.size();
                    selectedOpt = 0;
                } else {
                    int n = (int)categories[selectedCat].options.size();
                    selectedOpt = (selectedOpt - 1 + n) % n;
                }
                audio.play("move");
                return true;
            case SDLK_DOWN:
                if (!inOptionsPane) {
                    selectedCat = (selectedCat + 1) % (int)categories.size();
                    selectedOpt = 0;
                } else {
                    int n = (int)categories[selectedCat].options.size();
                    selectedOpt = (selectedOpt + 1) % n;
                }
                audio.play("move");
                return true;
            case SDLK_RIGHT:
                if (!inOptionsPane) {
                    inOptionsPane = true;
                    audio.play("move");
                } else {
                    adjustOption(1, audio);
                }
                return true;
            case SDLK_LEFT:
                if (inOptionsPane) {
                    auto& opt = categories[selectedCat].options[selectedOpt];
                    if (opt.type == SettingType::Slider || opt.type == SettingType::Cycle) {
                        adjustOption(-1, audio);
                    } else {
                        inOptionsPane = false;
                        audio.play("move");
                    }
                }
                return true;
            case SDLK_RETURN:
            case SDLK_z:
                if (!inOptionsPane) {
                    inOptionsPane = true;
                    audio.play("select");
                } else {
                    activateOption(audio);
                }
                return true;
            case SDLK_ESCAPE:
            case SDLK_x:
                audio.play("back");
                if (inOptionsPane) {
                    inOptionsPane = false;
                } else {
                    anim.close();
                    return false; // signal to return to Home
                }
                return true;
            default: break;
        }
        return true;
    }

    void render(SDL_Renderer* r, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm, const ThemeColors& th) {
        if (!anim.active) return;
        float a = anim.alpha();
        float s = anim.scale();

        // Tinted background overlay
        fillRoundedRect(r, 0, 0, 640, 480, 0, th.bgTop, a);

        int offsetY = static_cast<int>((1.0f - s) * 120.0f);

        // Header: "Settings" (left) + "search with FN+X" pill (right) matching 7.png
        drawText(r, fontLg, "Settings", 24, 62 + offsetY, th.textPrimary);

        int sx = 392, sy = 64 + offsetY, sw = 224, sh = 40;
        drawSoftShadow(r, sx, sy, sw, sh, 20, th.shadow, a);
        fillRoundedRect(r, sx, sy, sw, sh, 20, th.cardBg, a);
        drawRoundedRectBorder(r, sx, sy, sw, sh, 20, 2, th.cardBorder, a);
        std::string searchTxt = searchQuery.empty() ? "search with FN+X" : searchQuery;
        drawText(r, fontSm, searchTxt, sx + 20, sy + 11, th.textMuted);

        // Left pane: EmulationStation categories
        int lx = 24, ly = 122 + offsetY, lw = 216, lh = 330;
        drawSoftShadow(r, lx, ly, lw, lh, 20, th.shadow, a);
        fillRoundedRect(r, lx, ly, lw, lh, 20, th.cardBg, a);
        drawRoundedRectBorder(r, lx, ly, lw, lh, 20, 2, !inOptionsPane ? th.focusBorder : th.cardBorder, a);

        for (int i = 0; i < (int)categories.size(); ++i) {
            int iy = ly + 14 + i * 50;
            bool sel = (i == selectedCat);
            if (sel) {
                fillRoundedRect(r, lx + 10, iy, lw - 20, 42, 14, {224, 240, 255, 255}, a);
                drawRoundedRectBorder(r, lx + 10, iy, lw - 20, 42, 14, 2, th.focusBorder, a);
            }
            drawText(r, fontMd, categories[i].title, lx + 22, iy + 11, th.textPrimary);
        }

        // Right pane: Options for selected category
        int rx = 256, ry = 122 + offsetY, rw = 360, rh = 330;
        drawSoftShadow(r, rx, ry, rw, rh, 20, th.shadow, a);
        fillRoundedRect(r, rx, ry, rw, rh, 20, th.cardBg, a);
        drawRoundedRectBorder(r, rx, ry, rw, rh, 20, 2, inOptionsPane ? th.focusBorder : th.cardBorder, a);

        const auto& opts = categories[selectedCat].options;
        for (int i = 0; i < (int)opts.size(); ++i) {
            int oy = ry + 14 + i * 52;
            bool sel = (inOptionsPane && i == selectedOpt);
            if (sel) {
                fillRoundedRect(r, rx + 12, oy, rw - 24, 44, 14, {224, 240, 255, 255}, a);
                drawRoundedRectBorder(r, rx + 12, oy, rw - 24, 44, 14, 2, th.focusBorder, a);
            }
            drawText(r, fontSm, opts[i].label, rx + 22, oy + 6, th.textPrimary);
            drawText(r, fontSm, opts[i].description, rx + 22, oy + 24, th.textMuted);

            std::string valStr;
            if (opts[i].type == SettingType::Toggle) valStr = opts[i].boolVal ? "ON" : "OFF";
            else if (opts[i].type == SettingType::Slider) valStr = std::to_string(opts[i].intVal) + "%";
            else if (opts[i].type == SettingType::Cycle && !opts[i].choices.empty())
                valStr = opts[i].choices[opts[i].intVal % opts[i].choices.size()];
            else if (opts[i].type == SettingType::Info) valStr = opts[i].infoText;
            else if (opts[i].type == SettingType::Action) valStr = ">";

            drawText(r, fontSm, valStr, rx + rw - 95, oy + 13, th.textPrimary);
        }

        // Wi-Fi list modal popup if active
        if (wifiModalOpen) {
            fillRoundedRect(r, 0, 0, 640, 480, 0, th.tintOverlay, 0.75f * a);
            int wx = 90, wy = 80, ww = 460, wh = 320;
            drawSoftShadow(r, wx, wy, ww, wh, 24, th.shadow, a);
            fillRoundedRect(r, wx, wy, ww, wh, 24, th.cardBg, a);
            drawRoundedRectBorder(r, wx, wy, ww, wh, 24, 2, th.focusBorder, a);
            drawText(r, fontMd, "Wi-Fi Networks", wx + 24, wy + 18, th.textPrimary);
            for (int i = 0; i < (int)wifiList.size() && i < 5; ++i) {
                int ny = wy + 64 + i * 46;
                bool sel = (i == selectedWifi);
                if (sel) fillRoundedRect(r, wx + 16, ny, ww - 32, 40, 12, {220, 238, 255, 255}, a);
                std::string label = wifiList[i].ssid + (wifiList[i].connected ? " (Connected)" : "");
                drawText(r, fontSm, label, wx + 28, ny + 10, th.textPrimary);
                drawText(r, fontSm, std::to_string(wifiList[i].signal) + "%", wx + ww - 64, ny + 10, th.textMuted);
            }
        }
    }

private:
    void adjustOption(int dir, AudioManager& audio) {
        auto& opt = categories[selectedCat].options[selectedOpt];
        if (opt.type == SettingType::Slider) {
            opt.intVal = std::max(opt.minVal, std::min(opt.maxVal, opt.intVal + dir * 5));
            audio.play("move");
            if (opt.onChange) opt.onChange();
        } else if (opt.type == SettingType::Cycle && !opt.choices.empty()) {
            int n = (int)opt.choices.size();
            opt.intVal = (opt.intVal + dir + n) % n;
            audio.play("move");
            if (opt.onChange) opt.onChange();
        }
    }

    void activateOption(AudioManager& audio) {
        auto& opt = categories[selectedCat].options[selectedOpt];
        if (opt.type == SettingType::Toggle) {
            opt.boolVal = !opt.boolVal;
            audio.play("select");
            if (opt.onChange) opt.onChange();
        } else if (opt.type == SettingType::Cycle) {
            adjustOption(1, audio);
        } else if (opt.type == SettingType::Action) {
            audio.play("select");
            if (opt.onChange) opt.onChange();
        }
    }
};

} // namespace madora
