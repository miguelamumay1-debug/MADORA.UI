#pragma once
#include "DrawUtils.hpp"
#include "Animations.hpp"
#include "../core/Types.hpp"
#include "../core/AudioManager.hpp"
#include "../core/SystemBackend.hpp"
#include "../core/PortManager.hpp"
#include "../core/InputManager.hpp"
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
    std::function<void()> onOpenSetAvatar;
    std::function<void()> onOpenSetIcon;
    std::function<void()> onRefreshPorts;
    std::function<void()> onLaunchPortMaster;
    std::function<void()> onQuitApp;
    std::function<void()> onRebootAnim;
    std::function<void()> onShutdownAnim;
    std::function<void()> onOpenLockscreen;
    std::function<void()> onSwitchProfile;
    std::function<void(bool)> onSwapABChanged;
    std::function<void()> onAppearanceChanged;
    std::function<void(int)> onIconSizeChanged;
    std::function<void(const std::string&)> onLaunchTool;

    void buildCategories(MadoraConfig& cfg, AudioManager& audio) {
        categories.clear();

        SettingCategory ui{"ui", "Interfaz", "Tema, fondo, iconos y cristal", {}};
        ui.options.push_back({"theme_mode", "Theme Mode", "Light / Dark frosted glass", SettingType::Cycle, false, cfg.darkMode ? 1 : 0, 0, 0,
            {"Light", "Dark"}, "", [&cfg, this]() {
                cfg.darkMode = (categories[0].options[0].intVal == 1);
                if (onAppearanceChanged) onAppearanceChanged();
            }});
        ui.options.push_back({"accent_col", "Accent Color", "Focus border & glow", SettingType::Cycle, false, cfg.accentIdx, 0, 0,
            {"Sky Blue", "Mint", "Coral", "Lavender", "Amber"}, "", [&cfg, this]() {
                cfg.accentIdx = categories[0].options[1].intVal;
                if (onAppearanceChanged) onAppearanceChanged();
            }});
        ui.options.push_back({"bg_style", "Background", "Backdrop color gradient", SettingType::Cycle, false, cfg.bgStyleIdx, 0, 0,
            {"Sky", "Pure", "Mint", "Sunset"}, "", [&cfg, this]() {
                cfg.bgStyleIdx = categories[0].options[2].intVal;
                if (onAppearanceChanged) onAppearanceChanged();
            }});
        ui.options.push_back({"clear_wp", "Clear Wallpaper", "Return to gradient backdrop", SettingType::Action, false, 0, 0, 0, {}, "",
            [&cfg, this]() {
                cfg.wallpaperPath.clear();
                if (onAppearanceChanged) onAppearanceChanged();
            }});
        ui.options.push_back({"icon_size", "Icon Size", "Grid card density", SettingType::Cycle, false, cfg.iconSize, 0, 0,
            {"Small", "Normal", "Large"}, "", [&cfg, this]() {
                cfg.iconSize = categories[0].options[4].intVal;
                if (onIconSizeChanged) onIconSizeChanged(cfg.iconSize);
            }});
        ui.options.push_back({"profile_avatar", "Profile Picture", "Choose a PNG or JPG from Files", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onOpenSetAvatar) onOpenSetAvatar(); }});
        ui.options.push_back({"glass_strength", "Glass Opacity", "Adjust frosted panel strength", SettingType::Slider, false, cfg.glassStrength, 0, 100, {}, "",
            [&cfg, this]() {
                cfg.glassStrength = categories[0].options[6].intVal;
                if (onAppearanceChanged) onAppearanceChanged();
            }});
        ui.options.push_back({"glass_refraction", "Glass Refraction", "Adjust light and edge reflection", SettingType::Slider, false, cfg.glassRefraction, 0, 100, {}, "",
            [&cfg, this]() {
                cfg.glassRefraction = categories[0].options[7].intVal;
                if (onAppearanceChanged) onAppearanceChanged();
            }});
        ui.options.push_back({"fps", "Show Framerate", "Live 60 FPS overlay", SettingType::Toggle, cfg.showFps, 0, 0, 0, {}, "",
            [&cfg, this]() { cfg.showFps = categories[0].options[8].boolVal; }});
        ui.options.push_back({"clock24", "24-Hour Clock", "Top bar clock format", SettingType::Toggle, cfg.clock24h, 0, 0, 0, {}, "",
            [&cfg, this]() { cfg.clock24h = categories[0].options[9].boolVal; }});
        ui.options.push_back({"edithome", "Edit Home", "Reorder & resize icons", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onOpenEditHome) onOpenEditHome(); }});
        ui.options.push_back({"custom_icon", "Set Selected App Icon", "Choose PNG or JPG from Files", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onOpenSetIcon) onOpenSetIcon(); }});
        categories.push_back(ui);

        SettingCategory disp{"display", "Pantalla y energía", "Brillo, bloqueo y batería", {}};
        disp.options.push_back({"bright", "Brightness", "Screen backlight level", SettingType::Slider, false, cfg.brightness, 10, 100, {}, "",
            [&cfg, this]() {
                cfg.brightness = categories[1].options[0].intVal;
                SystemBackend::setBrightness(cfg.brightness);
                if (onAppearanceChanged) onAppearanceChanged();
            }});
        disp.options.push_back({"night_en", "Night Mode", "Warm blue-light filter", SettingType::Toggle, cfg.nightMode, 0, 0, 0, {}, "",
            [&cfg, this]() {
                cfg.nightMode = categories[1].options[1].boolVal;
                if (onAppearanceChanged) onAppearanceChanged();
            }});
        disp.options.push_back({"night_int", "Night Intensity", "Warm filter strength", SettingType::Slider, false, cfg.nightIntensity, 0, 100, {}, "",
            [&cfg, this]() {
                cfg.nightIntensity = categories[1].options[2].intVal;
                if (onAppearanceChanged) onAppearanceChanged();
            }});
        disp.options.push_back({"contrast", "Contrast", "Display contrast level", SettingType::Slider, false, cfg.contrast, 50, 150, {}, "",
            [&cfg, this]() {
                cfg.contrast = categories[1].options[3].intVal;
                if (onAppearanceChanged) onAppearanceChanged();
            }});
        disp.options.push_back({"screensaver", "Lock After Inactivity", "Minutes without input (0 = off)", SettingType::Slider, false, cfg.screenSaverMinutes, 0, 60, {}, "",
            [&cfg, this]() { cfg.screenSaverMinutes = categories[1].options[4].intVal; }});
        disp.options.push_back({"power_saver", "Ahorro de batería", "Reduce el perfil de CPU para alargar la batería", SettingType::Toggle, cfg.powerSaver, 0, 0, 0, {}, "",
            [&cfg, this]() {
                cfg.powerSaver = categories[1].options[5].boolVal;
                SystemBackend::setPowerSaver(cfg.powerSaver);
            }});
        categories.push_back(disp);

        SettingCategory snd{"sound", "Sonido", "Volumen, música y efectos", {}};
        snd.options.push_back({"vol", "System Volume", "Master output level", SettingType::Slider, false, cfg.systemVolume, 0, 100, {}, "",
            [&cfg, &audio, this]() {
                cfg.systemVolume = categories[2].options[0].intVal;
                audio.setMasterVolume(cfg.systemVolume);
                SystemBackend::setSystemVolume(cfg.systemVolume);
            }});
        snd.options.push_back({"bgm", "Frontend Music", "Play ambient BGM", SettingType::Toggle, cfg.bgmEnabled, 0, 0, 0, {}, "",
            [&cfg, &audio, this]() {
                cfg.bgmEnabled = categories[2].options[1].boolVal;
                audio.setBgmEnabled(cfg.bgmEnabled);
            }});
        snd.options.push_back({"sfx", "UI Sound Effects", "Navigation chimes", SettingType::Toggle, cfg.uiSoundsEnabled, 0, 0, 0, {}, "",
            [&cfg, &audio, this]() {
                cfg.uiSoundsEnabled = categories[2].options[2].boolVal;
                audio.setSfxEnabled(cfg.uiSoundsEnabled);
            }});
        snd.options.push_back({"out", "Audio Output", "Speaker / Headphones", SettingType::Cycle, false, 0, 0, 0,
            {"Auto", "Speaker", "Headphones"}, "", nullptr});
        categories.push_back(snd);

        SettingCategory net{"network", "Red", "Wi-Fi, conexión e IP", {}};
        net.options.push_back({"wifi_darkos", "dArkOS Wi-Fi (Wifi.sh)", "Launch official Wi-Fi tool", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() {
                std::string wsh = SystemBackend::findDarkosWifiScript();
                if (!wsh.empty() && onLaunchTool) {
                    onLaunchTool(wsh);
                } else {
                    wifiList = SystemBackend::scanWifi();
                    selectedWifi = 0;
                    wifiModalOpen = true;
                }
            }});
        net.options.push_back({"wifi_en", "Enable Wi-Fi", "Wireless adapter", SettingType::Toggle, cfg.wifiEnabled, 0, 0, 0, {}, "",
            [&cfg, this]() {
                cfg.wifiEnabled = categories[3].options[1].boolVal;
                SystemBackend::setWifiEnabled(cfg.wifiEnabled);
            }});
        net.options.push_back({"wifi_scan", "Scan & Connect", "Choose SSID", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() {
                wifiList = SystemBackend::scanWifi();
                selectedWifi = 0;
                wifiModalOpen = true;
            }});
        net.options.push_back({"ip", "IP Address", "Local network IP", SettingType::Info, false, 0, 0, 0, {}, SystemBackend::getIpAddress(), nullptr});
        categories.push_back(net);

        SettingCategory sys{"system", "Sistema", "Consola y controles", {}};
        sys.options.push_back({"lang", "Language", "Interface language", SettingType::Cycle, false, 0, 0, 0,
            {"Español", "English"}, "", nullptr});
        sys.options.push_back({"swapab", "Swap A / B", "Invert confirm/back", SettingType::Toggle, cfg.swapAB, 0, 0, 0, {}, "",
            [&cfg, this]() {
                cfg.swapAB = categories[4].options[1].boolVal;
                if (onSwapABChanged) onSwapABChanged(cfg.swapAB);
            }});
        sys.options.push_back({"storage", "Storage Free", "Space on /roms", SettingType::Info, false, 0, 0, 0, {}, SystemBackend::getStorageFree(cfg.portsDirectory), nullptr});
        sys.options.push_back({"temp", "CPU Temp", "RK3326 thermal", SettingType::Info, false, 0, 0, 0, {}, SystemBackend::getCpuTemp(), nullptr});
        sys.options.push_back({"ver", "Madora Version", "dArkOS RK3326", SettingType::Info, false, 0, 0, 0, {}, "Madora 1.0", nullptr});
        categories.push_back(sys);

        SettingCategory pm{"portmaster", "PortMaster", "Ports, contenido y carátulas", {}};
        pm.options.push_back({"pm_launch", "Open PortMaster", "Download & manage ports", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onLaunchPortMaster) onLaunchPortMaster(); }});
        pm.options.push_back({"pm_rescan", "Rescan Ports & Covers", "Reload all installed ports", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onRefreshPorts) onRefreshPorts(); }});
        pm.options.push_back({"pm_dir", "Ports Folder", "Active PortMaster path", SettingType::Info, false, 0, 0, 0, {}, cfg.portsDirectory, nullptr});
        pm.options.push_back({"pm_cov", "Custom Covers", "Put PNG/JPG in covers/", SettingType::Info, false, 0, 0, 0, {}, "/roms/madora/covers", nullptr});
        pm.options.push_back({"wid_dir", "Widgets Folder", "Custom Home images", SettingType::Info, false, 0, 0, 0, {}, cfg.widgetsDirectory, nullptr});
        categories.push_back(pm);

        SettingCategory toolsCat{"tools", "Herramientas", "Utilidades del sistema dArkOS", {}};
        auto scannedTools = PortManager::scanTools();
        if (scannedTools.empty()) {
            toolsCat.options.push_back({"no_tools", "No Tools Found", "/opt/system/Tools or /roms/tools", SettingType::Info, false, 0, 0, 0, {}, "Empty", nullptr});
        } else {
            for (const auto& t : scannedTools) {
                std::string cmd = t.launchCmd;
                toolsCat.options.push_back({t.id, t.title, "Run dArkOS script", SettingType::Action, false, 0, 0, 0, {}, "",
                    [this, cmd]() { if (onLaunchTool) onLaunchTool(cmd); }});
            }
        }
        categories.push_back(toolsCat);

        SettingCategory quit{"quit", "Perfiles y apagado", "Bloqueo, usuarios y energía", {}};
        quit.options.push_back({"lock", "Lock Screen", "Show lockscreen", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onOpenLockscreen) onOpenLockscreen(); }});
        quit.options.push_back({"profile", "Switch User", "Multi-user profiles", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onSwitchProfile) onSwitchProfile(); }});
        quit.options.push_back({"restart_ui", "Restart Madora", "Reload frontend", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onQuitApp) onQuitApp(); }});
        quit.options.push_back({"reboot", "Reboot System", "Restart handheld", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onRebootAnim) onRebootAnim(); else SystemBackend::rebootSystem(); }});
        quit.options.push_back({"poweroff", "Shutdown", "Power off safely", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onShutdownAnim) onShutdownAnim(); else SystemBackend::shutdownSystem(); }});
        categories.push_back(quit);
    }

    bool handleAction(NavAction act, AudioManager& audio) {
        if (!anim.active || anim.closing) return false;

        if (wifiModalOpen) {
            switch (act) {
                case NavAction::Up:
                    if (!wifiList.empty()) selectedWifi = (selectedWifi - 1 + (int)wifiList.size()) % (int)wifiList.size();
                    audio.play("move");
                    return true;
                case NavAction::Down:
                    if (!wifiList.empty()) selectedWifi = (selectedWifi + 1) % (int)wifiList.size();
                    audio.play("move");
                    return true;
                case NavAction::A:
                    if (!wifiList.empty() && onConnectWifiPrompt) {
                        audio.play("select");
                        wifiModalOpen = false;
                        onConnectWifiPrompt(wifiList[selectedWifi].ssid);
                    }
                    return true;
                case NavAction::B:
                    audio.play("back");
                    wifiModalOpen = false;
                    return true;
                default: return true;
            }
        }

        switch (act) {
            case NavAction::SearchCombo:
            case NavAction::Y:
                audio.play("select");
                if (onOpenSearch) onOpenSearch();
                return true;
            case NavAction::Up:
                if (!inOptionsPane) {
                    selectedCat = (selectedCat - 1 + (int)categories.size()) % (int)categories.size();
                    selectedOpt = 0;
                } else {
                    int n = (int)categories[selectedCat].options.size();
                    selectedOpt = (selectedOpt - 1 + n) % n;
                }
                audio.play("move");
                return true;
            case NavAction::Down:
                if (!inOptionsPane) {
                    selectedCat = (selectedCat + 1) % (int)categories.size();
                    selectedOpt = 0;
                } else {
                    int n = (int)categories[selectedCat].options.size();
                    selectedOpt = (selectedOpt + 1) % n;
                }
                audio.play("move");
                return true;
            case NavAction::Right:
                if (!inOptionsPane) {
                    inOptionsPane = true;
                    audio.play("move");
                } else {
                    adjustOption(1, audio);
                }
                return true;
            case NavAction::Left:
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
            case NavAction::A:
                if (!inOptionsPane) {
                    inOptionsPane = true;
                    audio.play("select");
                } else {
                    activateOption(audio);
                }
                return true;
            case NavAction::B:
                audio.play("back");
                if (inOptionsPane) {
                    inOptionsPane = false;
                } else {
                    anim.close();
                    return false;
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

        GlassCache::drawBackdrop(r, th);
        int offsetY = static_cast<int>((1.0f - s) * 90.0f);

        drawText(r, fontLg, "Settings", 32, 62 + offsetY, th.textPrimary, false, false, a);

        int sx = 392, sy = 62 + offsetY, sw = 216, sh = 38;
        GlassCache::drawGlass(r, sx, sy, sw, sh, 19, false, th, a);
        std::string searchTxt = searchQuery.empty() ? "search with FN+X" : searchQuery;
        drawText(r, fontSm, searchTxt, sx + sw / 2, sy + sh / 2, th.textMuted, true, true, a);

        int lx = 32, ly = 118 + offsetY, lw = 204, lh = 336;
        GlassCache::drawGlass(r, lx, ly, lw, lh, 22, !inOptionsPane, th, a);
        bool isDark = (th.bgTop.r < 128);
        SDL_Color selTint = isDark ? SDL_Color{56, 78, 112, 248} : SDL_Color{226, 242, 255, 248};

        int catStart = std::max(0, selectedCat - 5);
        for (int i = catStart; i < (int)categories.size() && i < catStart + 6; ++i) {
            int rowIdx = i - catStart;
            int iy = ly + 14 + rowIdx * 51;
            bool sel = (i == selectedCat);
            if (sel) {
                GlassCache::drawGlass(r, lx + 10, iy, lw - 20, 42, 14, !inOptionsPane, th, a, selTint);
            }
            drawText(r, fontMd, categories[i].title, lx + 22, iy + 11, th.textPrimary, false, false, a);
        }

        int rx = 252, ry = 118 + offsetY, rw = 356, rh = 336;
        GlassCache::drawGlass(r, rx, ry, rw, rh, 22, inOptionsPane, th, a);

        const auto& opts = categories[selectedCat].options;
        int optStart = std::max(0, selectedOpt - 5);
        for (int i = optStart; i < (int)opts.size() && i < optStart + 6; ++i) {
            int rowIdx = i - optStart;
            int oy = ry + 14 + rowIdx * 52;
            bool sel = (inOptionsPane && i == selectedOpt);
            if (sel) {
                GlassCache::drawGlass(r, rx + 12, oy, rw - 24, 44, 14, true, th, a, selTint);
            }
            drawText(r, fontSm, opts[i].label, rx + 24, oy + 6, th.textPrimary, false, false, a);
            drawText(r, fontSm, opts[i].description, rx + 24, oy + 24, th.textMuted, false, false, a);

            std::string valStr;
            if (opts[i].type == SettingType::Toggle) valStr = opts[i].boolVal ? "ON" : "OFF";
            else if (opts[i].type == SettingType::Slider) valStr = std::to_string(opts[i].intVal) + "%";
            else if (opts[i].type == SettingType::Cycle && !opts[i].choices.empty())
                valStr = opts[i].choices[opts[i].intVal % opts[i].choices.size()];
            else if (opts[i].type == SettingType::Info) valStr = opts[i].infoText;
            else if (opts[i].type == SettingType::Action) valStr = ">";

            drawTextRight(r, fontSm, valStr, rx + rw - 24, oy + 14, th.textPrimary, a);
        }

        if (wifiModalOpen) {
            fillRoundedRect(r, 0, 0, 640, 480, 0, th.tintOverlay, 0.72f * a);
            int wx = 90, wy = 80, ww = 460, wh = 320;
            GlassCache::drawGlass(r, wx, wy, ww, wh, 24, true, th, a);
            drawText(r, fontMd, "Wi-Fi Networks", wx + 24, wy + 18, th.textPrimary, false, false, a);
            for (int i = 0; i < (int)wifiList.size() && i < 5; ++i) {
                int ny = wy + 64 + i * 46;
                bool sel = (i == selectedWifi);
                if (sel) GlassCache::drawGlass(r, wx + 16, ny, ww - 32, 40, 12, true, th, a, {226, 242, 255, 248});
                std::string label = wifiList[i].ssid + (wifiList[i].connected ? " (Connected)" : "");
                drawText(r, fontSm, label, wx + 28, ny + 11, th.textPrimary, false, false, a);
                drawText(r, fontSm, std::to_string(wifiList[i].signal) + "%", wx + ww - 64, ny + 11, th.textMuted, false, false, a);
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
