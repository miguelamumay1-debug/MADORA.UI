#pragma once
#include "DrawUtils.hpp"
#include "MotionSpec.hpp"
#include "Animations.hpp"
#include "TextureCache.hpp"
#include "../core/Types.hpp"
#include "../core/AudioManager.hpp"
#include "../core/SystemBackend.hpp"
#include "../core/PortManager.hpp"
#include "../core/EmulatorManager.hpp"
#include "../core/InputManager.hpp"
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <vector>
#include <string>
#include <functional>
#include <iterator>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <unordered_map>
#include <thread>
#include <mutex>
#include <atomic>

namespace madora {

class SettingsView {
public:
    PopupTransition anim;
    SettingsView() { anim.duration = 0.65f; }
    std::vector<SettingCategory> categories;
    int selectedCat = 0;
    int selectedOpt = 0;
    bool inOptionsPane = false;
    bool editingOption = false;
    float categoryPosition = 0.0f;
    float categoryVelocity = 0.0f;
    float categoryEnterTime = 1.0f;
    float categoryScroll = 0.0f;
    float optionScroll = 0.0f;
    int scrollCategory = -1;
    float selectionY = 0.0f;
    float selectionVelocity = 0.0f;
    float selectionAccumulator = 0.0f;
    void updateMotion(float dt) {
        if (!anim.active) return;
        if (scrollCategory != selectedCat) {
            scrollCategory = selectedCat;
            categoryEnterTime = 0.0f;
            optionScroll = 0.0f;
            selectionY = selectedOpt * 52.0f;
            selectionVelocity = 0.0f;
        }
        powerSlide += ((pendingPowerAction.empty() ? 0.0f : powerSlideTarget) - powerSlide)*(1.0f-std::exp(-14.0f*std::max(0.0f,dt)));
        powerConfirmProgress += ((pendingPowerAction.empty() ? 0.0f : 1.0f)-powerConfirmProgress)*(1.0f-std::exp(-16.0f*std::max(0.0f,dt)));
        categoryEnterTime = std::min(1.0f, categoryEnterTime + std::max(0.0f, dt) * 5.0f);
        const float k = 1.0f - std::exp(-42.0f * std::max(0.0f, dt));
        const float step = std::min(0.05f, std::max(0.0f, dt));
        categoryVelocity += (520.0f * (selectedCat - categoryPosition) - 35.0f * categoryVelocity) * step;
        categoryPosition += categoryVelocity * step;
        categoryScroll += (std::max(0.0f, categoryPosition - 1.5f) - categoryScroll) * k;
        const int visible = 6;
        optionScroll += (std::max(0, selectedOpt - (visible - 1)) - optionScroll) * k;
        constexpr float fixedStep = 1.0f / 240.0f;
        selectionAccumulator += std::min(0.05f, std::max(0.0f, dt));
        while (selectionAccumulator >= fixedStep) {
            const float error = selectedOpt * 52.0f - selectionY;
            selectionVelocity += (750.0f * error - 44.0f * selectionVelocity) * fixedStep;
            selectionY += selectionVelocity * fixedStep;
            selectionAccumulator -= fixedStep;
        }
    }
    std::string searchQuery;
    std::vector<WifiNetwork> wifiList;
    bool wifiModalOpen = false;
    int selectedWifi = 0;
    bool factoryResetConfirm = false;
    std::string pendingPowerAction;
    float powerConfirmProgress = 0.0f;
    float powerSlide = 0.0f;
    float powerSlideTarget = 0.0f;
    enum class VisualEditor { None, Palette, Background, LockLayout };
    VisualEditor visualEditor = VisualEditor::None;
    int editorX = 0, editorY = 0, editorPiece = 0;
    bool editorHolding = false;
    MadoraConfig* editorConfig = nullptr;
    MadoraConfig* previewConfig = nullptr;
    int editValues[8]{};
    static SDL_Color paletteColor(int row, int col) {
        static const SDL_Color hues[] = {{240,70,80,255},{245,135,50,255},{235,195,45,255},
            {95,185,85,255},{45,185,175,255},{65,135,240,255},{145,95,225,255},{225,80,155,255}};
        const auto h = hues[std::clamp(row,0,7)];
        const float t = (std::clamp(col,0,8) - 4) / 5.0f;
        auto shade = [t](int c) { return Uint8(std::clamp(t >= 0 ? c * (1.0f-t) : c + (255-c)*(-t), 0.0f, 255.0f)); };
        return {shade(h.r), shade(h.g), shade(h.b), 255};
    }
    void openVisualEditor(VisualEditor mode, MadoraConfig& cfg) {
        visualEditor = mode; editorConfig = &cfg; editorX = editorY = editorPiece = 0; editorHolding = false;
        editValues[0] = cfg.lockClockX; editValues[1] = cfg.lockClockY;
        editValues[2] = cfg.lockDateX; editValues[3] = cfg.lockDateY;
        editValues[4] = cfg.lockNoticesX; editValues[5] = cfg.lockNoticesY;
        editValues[6] = cfg.lockClockSize; editValues[7] = cfg.lockBackgroundStyle;
        if (mode == VisualEditor::Background) { editorX = cfg.lockBackgroundStyle % 3; editorY = cfg.lockBackgroundStyle / 3; }
        if (mode == VisualEditor::Palette) {
            int n = cfg.accentIdx >= 8 ? cfg.accentIdx - 8 : 5*9+4;
            editorX = n % 9; editorY = n / 9;
        }
    }
    bool softwareGuideOpen = false;
    int softwareGuidePage = 0; // 0 = novedades, 1 = actualizaciones
    int softwareGuideScroll = 0;
    std::string profileName;
    std::string profileAvatarPath;
    std::string softwareCommitText;
    int lockContinuePreviewScale = 100;
    std::string scraperProgressText = "Listo para importar metadatos de EmulationStation";
    int scraperProgressPercent = 0;
    bool scraperRunning = false;
    std::string portMasterStatusText = "Comprobación automática al iniciar";
    std::thread changelogWorker;
    std::mutex changelogMutex;
    std::vector<std::string> remoteChangelogLines;
    bool changelogFetchStarted = false;
    std::atomic<bool> changelogFetchComplete{false};

    ~SettingsView() {
        if (changelogWorker.joinable()) changelogWorker.join();
    }

    std::function<void()> onOpenSearch;
    std::function<void()> onCompanion;
    std::function<void()> onCompanionStop;
    std::function<void()> onHostStart;
    std::function<void()> onHostStop;
    std::function<void(int)> onHostModeChanged;
    std::string hostInfo = "Inactivo";
    std::string companionInfo = "Desactivado";
    std::function<void(const std::string& ssid)> onConnectWifiPrompt;
    std::function<void()> onOpenEditHome;
    std::function<void()> onOpenSetAvatar;
    std::function<void()> onOpenRenameProfile;
    std::function<void()> onOpenLockScreenWallpaper;
    std::function<void()> onOpenWallpaper;
    std::function<void()> onConfigureLockPin;
    std::function<void()> onRemoveLockPin;
    std::function<void()> onOpenSetIcon;
    std::function<void()> onRefreshPorts;
    std::function<void()> onLaunchPortMaster;
    std::function<void()> onStartScraper;
    std::function<void()> onPauseScraper;
    std::function<void()> onCancelScraper;
    std::function<void()> onQuitApp;
    std::function<void()> onRebootAnim;
    std::function<void()> onShutdownAnim;
    std::function<void()> onSuspendAnim;
    std::function<void()> onFactoryReset;
    std::function<void()> onOpenLockscreen;
    std::function<void()> onSwitchProfile;
    std::function<void()> onUpdateMadora;
    std::function<void()> onCheckPortUpdates;
    std::function<void(bool)> onSwapABChanged;
    std::function<void()> onAppearanceChanged;
    std::function<void()> onSettingsChanged;
    std::function<void(bool)> onRetroArchApplyResult;
    std::function<void(bool)> onAudioOutputApplyResult;
    std::function<void(int)> onIconSizeChanged;
    std::function<void(const std::string&)> onLaunchTool;

    void setPortMasterStatus(const std::string& text) {
        portMasterStatusText = text;
        for (auto& category : categories) {
            for (auto& option : category.options) {
                if (option.id == "pm_update_status") option.infoText = portMasterStatusText;
            }
        }
    }

    void setSoftwareUpdateStatus(const std::string& text) {
        for (auto& category : categories) for (auto& option : category.options)
            if (option.id == "updates") option.infoText = text;
    }
    void setSoftwareCommit(const std::string& text) {
        softwareCommitText = text.empty() ? "No disponible" : text.substr(0, 12);
        for (auto& category : categories) for (auto& option : category.options)
            if (option.id == "software_commit") option.infoText = softwareCommitText;
    }

    bool openCategory(const std::string& id) {
        const std::string requested = id == "lockscreen" ? "ui" :
            id == "collections" || id == "scraper" ? "games" :
            id == "advanced" ? "system" : id;
        for (int i = 0; i < static_cast<int>(categories.size()); ++i) {
            if (categories[i].id != requested) continue;
            selectedCat = i;
            selectedOpt = 0;
            inOptionsPane = true;
            editingOption = false;
            return true;
        }
        return false;
    }

    void buildCategories(MadoraConfig& cfg, AudioManager& audio, const std::string& romsRoot = "/roms") {
        categories.clear();
        selectedCat = 0;
        categoryPosition = categoryVelocity = 0.0f;
        selectedOpt = 0;
        inOptionsPane = false;
        editingOption = false;
        profileName = cfg.activeUser;
        previewConfig = &cfg;
        profileAvatarPath = cfg.avatarPath;
        lockContinuePreviewScale = cfg.lockscreenContinueScale;

        SettingCategory ui{"ui", "Interfaz de usuario", "Tema, apariencia, pantalla y energía", {}};
        ui.options.push_back({"theme_mode", "Tema", "Paleta clara u oscura", SettingType::Cycle, false, cfg.darkMode ? 1 : 0, 0, 0,
            {"Claro", "Oscuro"}, "", [&cfg, this]() {
                cfg.darkMode = (optionIntValue("theme_mode") == 1);
                if (onAppearanceChanged) onAppearanceChanged();
            }});
        ui.options.push_back({"glass_transparency", "Transparencia del glass", "Un valor alto deja pasar más fondo y luz", SettingType::Slider, false,
            cfg.glassTransparency, 20, 80, {}, "", [&cfg, this]() {
                cfg.glassTransparency = std::clamp(optionIntValue("glass_transparency"), 20, 80);
                if (onAppearanceChanged) onAppearanceChanged();
            }});
        ui.options.push_back({"accent_col", "Paleta de color", "Elige un tono y su intensidad", SettingType::Action, false, 0, 0, 0,
            {}, "Editar", [&cfg, this]() { openVisualEditor(VisualEditor::Palette, cfg); }});
        ui.options.push_back({"home_layout", "Tema de visualización", "Diseño de la pantalla de inicio", SettingType::Cycle, false, cfg.homeLayout, 0, 0,
            {"Dinámico", "Cuadrícula Wii", "LITE"}, "", [&cfg, this]() {
                cfg.homeLayout = optionIntValue("home_layout");
                if (onAppearanceChanged) onAppearanceChanged();
            }});
        ui.options.push_back({"wallpaper", "Fondo de pantalla", "Elegir una imagen para la interfaz", SettingType::Action, false, 0, 0, 0, {}, cfg.wallpaperPath.empty() ? "Predeterminado" : "Personalizado",
            [this]() { if (onOpenWallpaper) onOpenWallpaper(); }});
        ui.options.push_back({"lock_background", "Fondo de bloqueo", "Aurora, Liso, Atardecer, Océano, Cuadros o Halo", SettingType::Action, false, 0, 0, 0,
            {}, "Elegir", [&cfg, this]() { openVisualEditor(VisualEditor::Background, cfg); }});
        ui.options.push_back({"lock_layout", "Disposición del bloqueo", "Mueve reloj, fecha y avisos", SettingType::Action, false, 0, 0, 0,
            {}, "Editar", [&cfg, this]() { openVisualEditor(VisualEditor::LockLayout, cfg); }});
        ui.options.push_back({"clear_wp", "Quitar fondo", "Volver al fondo de Madora", SettingType::Action, false, 0, 0, 0, {}, "",
            [&cfg, this]() {
                cfg.wallpaperPath.clear();
                if (onAppearanceChanged) onAppearanceChanged();
            }});
        ui.options.push_back({"icon_size", "Tamaño de iconos", "Densidad de las tarjetas", SettingType::Cycle, false, cfg.iconSize, 0, 0,
            {"Pequeño", "Normal", "Grande"}, "", [&cfg, this]() {
                cfg.iconSize = optionIntValue("icon_size");
                if (onIconSizeChanged) onIconSizeChanged(cfg.iconSize);
            }});
        ui.options.push_back({"edithome", "Editar inicio", "Ordenar y cambiar tamaño de iconos", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onOpenEditHome) onOpenEditHome(); }});
        ui.options.push_back({"clock24", "Reloj de 24 horas", "Formato del reloj", SettingType::Toggle, cfg.clock24h, 0, 0, 0, {}, "",
            [&cfg, this]() { cfg.clock24h = optionBoolValue("clock24"); }});
        categories.push_back(ui);

        SettingCategory account{"account", "Cuenta", "Perfil local de Madora", {}};
        account.options.push_back({"account_avatar", "Cambiar imagen", "Elegir una foto de perfil redonda", SettingType::Action, false, 0, 0, 0, {}, "", [this]() { if (onOpenSetAvatar) onOpenSetAvatar(); }});
        account.options.push_back({"account_name", "Cambiar nombre", "Nombre visible para este perfil", SettingType::Action, false, 0, 0, 0, {}, cfg.activeUser, [this]() { if (onOpenRenameProfile) onOpenRenameProfile(); }});
        account.options.push_back({"account_age", "Edad", "Dato de perfil opcional", SettingType::Info, false, 0, 0, 0, {}, cfg.profileAge.empty() ? "Sin indicar" : cfg.profileAge, nullptr});
        account.options.push_back({"account_profiles", "Administrar usuarios", "Cambiar al perfil local de otra persona", SettingType::Action, false, 0, 0, 0, {}, "", [this]() { if (onSwitchProfile) onSwitchProfile(); }});
        categories.push_back(std::move(account));

        SettingCategory lockscreen{"lockscreen", "Pantalla de bloqueo", "Ajusta y previsualiza la apariencia", {}};
        lockscreen.options.push_back({"lock_distortion", "Efecto de distorsión", "Forma visual del reloj y la pantalla", SettingType::Cycle, false, cfg.lockscreenDistortion, 0, 0,
            {"Ninguno", "Ondulado", "Perspectiva", "Prisma"}, "", [&cfg, this]() { cfg.lockscreenDistortion = optionIntValue("lock_distortion"); if (onSettingsChanged) onSettingsChanged(); }});
        lockscreen.options.push_back({"lock_wallpaper", "Fondo de pantalla", "Elegir imagen para la pantalla de bloqueo", SettingType::Action, false, 0, 0, 0, {}, cfg.lockscreenWallpaperPath.empty() ? "Predeterminado" : "Personalizado", [this]() { if (onOpenLockScreenWallpaper) onOpenLockScreenWallpaper(); }});
        lockscreen.options.push_back({"lock_clock_color", "Color del reloj", "Color principal de la hora", SettingType::Cycle, false, cfg.lockscreenClockColor, 0, 0,
            {"Grafito", "Azul", "Lavanda", "Menta", "Blanco"}, "", [&cfg, this]() { cfg.lockscreenClockColor = optionIntValue("lock_clock_color"); if (onSettingsChanged) onSettingsChanged(); }});
        lockscreen.options.push_back({"lock_outline", "Estilo de contorno", "Contorno claro, fino o marcado", SettingType::Cycle, false, cfg.lockscreenOutlineStyle, 0, 0,
            {"Suave", "Fino", "Marcado"}, "", [&cfg, this]() { cfg.lockscreenOutlineStyle = optionIntValue("lock_outline"); if (onSettingsChanged) onSettingsChanged(); }});
        lockscreen.options.push_back({"lock_continue_size", "Tamaño de Continuar", "Ajusta el acceso al juego suspendido", SettingType::Slider, false, cfg.lockscreenContinueScale, 75, 130, {}, "",
            [&cfg, this]() { cfg.lockscreenContinueScale = optionIntValue("lock_continue_size"); lockContinuePreviewScale = cfg.lockscreenContinueScale; if (onSettingsChanged) onSettingsChanged(); }});
        lockscreen.options.push_back({"lock_pin_setup", cfg.pinCode.empty() ? "Configurar PIN" : "Cambiar PIN", "Usa un PIN numérico de seis dígitos para desbloquear", SettingType::Action, false, 0, 0, 0, {}, cfg.pinCode.empty() ? "Sin configurar" : "PIN activo", [this]() { if (onConfigureLockPin) onConfigureLockPin(); }});
        if (!cfg.pinCode.empty())
            lockscreen.options.push_back({"lock_pin_remove", "Quitar PIN", "Solicita el PIN actual antes de quitarlo", SettingType::Action, false, 0, 0, 0, {}, "PIN activo", [this]() { if (onRemoveLockPin) onRemoveLockPin(); }});
        categories.push_back(std::move(lockscreen));

        SettingCategory disp{"display", "Pantalla y energía", "Brillo, bloqueo y batería", {}};
        disp.options.push_back({"bright", "Brillo", "Nivel de iluminación de pantalla", SettingType::Slider, false, cfg.brightness, 10, 100, {}, "",
            [&cfg, this]() {
                cfg.brightness = optionIntValue("bright");
                SystemBackend::setBrightness(cfg.brightness);
                if (onAppearanceChanged) onAppearanceChanged();
            }});
        disp.options.push_back({"night_en", "Modo nocturno", "Filtro cálido para la pantalla", SettingType::Toggle, cfg.nightMode, 0, 0, 0, {}, "",
            [&cfg, this]() {
                cfg.nightMode = optionBoolValue("night_en");
                if (onAppearanceChanged) onAppearanceChanged();
            }});
        disp.options.push_back({"night_int", "Intensidad nocturna", "Nivel del filtro cálido", SettingType::Slider, false, cfg.nightIntensity, 0, 100, {}, "",
            [&cfg, this]() {
                cfg.nightIntensity = optionIntValue("night_int");
                if (onAppearanceChanged) onAppearanceChanged();
            }});
        disp.options.push_back({"contrast", "Contraste", "Nivel de contraste de pantalla", SettingType::Slider, false, cfg.contrast, 50, 150, {}, "",
            [&cfg, this]() {
                cfg.contrast = optionIntValue("contrast");
                if (onAppearanceChanged) onAppearanceChanged();
            }});
        disp.options.push_back({"screensaver", "Bloquear por inactividad", "Minutos sin usar (0 = desactivado)", SettingType::Slider, false, cfg.screenSaverMinutes, 0, 60, {}, "",
            [&cfg, this]() { cfg.screenSaverMinutes = optionIntValue("screensaver"); }});
        disp.options.push_back({"power_saver", "Ahorro de batería", "Reduce el perfil de CPU para alargar la batería", SettingType::Toggle, cfg.powerSaver, 0, 0, 0, {}, "",
            [&cfg, this]() {
                cfg.powerSaver = optionBoolValue("power_saver");
                SystemBackend::setPowerSaver(cfg.powerSaver);
            }});
        categories.push_back(disp);

        SettingCategory snd{"sound", "Sonido", "Volumen, música y efectos", {}};
        snd.options.push_back({"vol", "Volumen general", "Nivel principal de audio", SettingType::Slider, false, cfg.systemVolume, 0, 100, {}, "",
            [&cfg, &audio, this]() {
                cfg.systemVolume = optionIntValue("vol");
                audio.setMasterVolume(cfg.systemVolume);
                SystemBackend::setSystemVolume(cfg.systemVolume);
            }});
        snd.options.push_back({"bgm", "Música de Madora", "Reproducir música de fondo", SettingType::Toggle, cfg.bgmEnabled, 0, 0, 0, {}, "",
            [&cfg, &audio, this]() {
                cfg.bgmEnabled = optionBoolValue("bgm");
                audio.setBgmEnabled(cfg.bgmEnabled);
            }});
        snd.options.push_back({"bgm_games", "Música durante juegos", "Mantener música de Madora al jugar", SettingType::Toggle, cfg.bgmInGames, 0, 0, 0, {}, "",
            [&cfg, &audio, this]() {
                cfg.bgmInGames = optionBoolValue("bgm_games");
                audio.bgmInGames = cfg.bgmInGames;
            }});
        std::vector<std::string> trackNames;
        for (const auto& track : audio.tracks) trackNames.push_back(track.title);
        if (!trackNames.empty()) {
            snd.options.push_back({"bgm_track", "Pista de fondo", "Elige la música de la interfaz", SettingType::Cycle, false, audio.currentTrackIdx, 0, 0, trackNames, "",
                [&audio, this]() { audio.playTrack(optionIntValue("bgm_track")); }});
        } else {
            snd.options.push_back({"bgm_empty", "Pista de fondo", "Añade audio a madora/music en EASYROMS", SettingType::Info, false, 0, 0, 0, {}, "Sin pistas", {}});
        }
        snd.options.push_back({"sfx", "Sonidos de interfaz", "Efectos de navegación", SettingType::Toggle, cfg.uiSoundsEnabled, 0, 0, 0, {}, "",
            [&cfg, &audio, this]() {
                cfg.uiSoundsEnabled = optionBoolValue("sfx");
                audio.setSfxEnabled(cfg.uiSoundsEnabled);
            }});
        int audioOutput = 0;
        for (const auto& entry : cfg.preferences) {
            if (entry.rfind("audio_output=", 0) == 0) {
                try { audioOutput = std::max(0, std::min(2, std::stoi(entry.substr(13)))); } catch (...) {}
            }
        }
        snd.options.push_back({"out", "Salida de audio", "Automática, altavoz o auriculares", SettingType::Cycle, false, audioOutput, 0, 0,
            {"Automática", "Altavoz", "Auriculares"}, "", [this, &cfg]() {
                const int output = optionIntValue("out");
                const std::string prefix = "audio_output=";
                cfg.preferences.erase(std::remove_if(cfg.preferences.begin(), cfg.preferences.end(), [&](const std::string& entry) {
                    return entry.rfind(prefix, 0) == 0;
                }), cfg.preferences.end());
                cfg.preferences.push_back(prefix + std::to_string(output));
                if (onAudioOutputApplyResult) onAudioOutputApplyResult(SystemBackend::setAudioOutput(output));
            }});
        categories.push_back(snd);

        SettingCategory net{"network", "Red", "Wi-Fi, conexión e IP", {}};
        net.options.push_back({"wifi_darkos", "Wi-Fi de dArkOS", "Abrir la herramienta Wifi.sh oficial", SettingType::Action, false, 0, 0, 0, {}, "",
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
        net.options.push_back({"wifi_en", "Activar Wi-Fi", "Adaptador inalámbrico", SettingType::Toggle, cfg.wifiEnabled, 0, 0, 0, {}, "",
            [&cfg, this]() {
                cfg.wifiEnabled = optionBoolValue("wifi_en");
                SystemBackend::setWifiEnabled(cfg.wifiEnabled);
            }});
        net.options.push_back({"wifi_scan", "Buscar y conectar", "Elegir una red disponible", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() {
                wifiList = SystemBackend::scanWifi();
                selectedWifi = 0;
                wifiModalOpen = true;
            }});
        net.options.push_back({"ip", "Dirección IP", "IP de la red local", SettingType::Info, false, 0, 0, 0, {}, SystemBackend::getIpAddress(), nullptr});
        net.options.push_back({"hostname", "Nombre del equipo", "Identificador de red", SettingType::Info, false, 0, 0, 0, {}, SystemBackend::getHostname(), nullptr});
        net.options.push_back({"ssh_status", "SSH", "Servicio remoto; se administra desde dArkOS", SettingType::Info, false, 0, 0, 0, {}, "Estado del sistema", nullptr});
        net.options.push_back({"samba_status", "Samba", "Compartir EASYROMS por red desde dArkOS", SettingType::Info, false, 0, 0, 0, {}, "Estado del sistema", nullptr});
        net.options.push_back({"mymadora", "myMadora por Wi-Fi", "Activa o detén la conexión local con el PC", SettingType::Action, false, 0, 0, 0, {}, companionInfo, [this]() { if (onCompanion) onCompanion(); }});
        net.options.push_back({"mymadora_stop", "Desconectar myMadora", "Cerrar la conexión con el PC", SettingType::Action, false, 0, 0, 0, {}, "Detener", [this]() { if (onCompanionStop) onCompanionStop(); }});
        net.options.push_back({"host_start", "Madora Host Alpha", "Compartir pantalla 480p con la TV en la red local", SettingType::Action, false, 0, 0, 0, {}, hostInfo, [this]() { if (onHostStart) onHostStart(); }});
        int hostMode = 1;
        for (const auto& entry : cfg.preferences) if (entry.rfind("host_mode=", 0) == 0) {
            try { hostMode = std::max(0, std::min(2, std::stoi(entry.substr(10)))); } catch (...) {}
        }
        net.options.push_back({"host_mode", "Calidad de transmisión", "Ajusta el equilibrio entre fluidez y carga", SettingType::Cycle, false, hostMode, 0, 0,
            {"Estable · 15 FPS", "Equilibrado · 20 FPS", "Fluido · 30 FPS"}, "", [this, &cfg]() {
                const int value = currentPreferenceIndex("host_mode");
                savePreference(cfg, "host_mode", std::to_string(value));
                if (onHostModeChanged) onHostModeChanged(value);
                if (onSettingsChanged) onSettingsChanged();
            }});
        net.options.push_back({"host_stop", "Detener Madora Host", "Cerrar la transmisión de pantalla", SettingType::Action, false, 0, 0, 0, {}, "Detener", [this]() { if (onHostStop) onHostStop(); }});
        categories.push_back(net);

        SettingCategory sys{"system", "Sistema", "Consola, perfiles, energía y mantenimiento", {}};
        sys.options.push_back({"lang", "Idioma", "Idioma de la interfaz", SettingType::Cycle, false, 0, 0, 0,
            {"Español", "English"}, "", nullptr});
        sys.options.push_back({"swapab", "Intercambiar A y B", "Invertir confirmar y volver", SettingType::Toggle, cfg.swapAB, 0, 0, 0, {}, "",
            [&cfg, this]() {
                cfg.swapAB = optionBoolValue("swapab");
                if (onSwapABChanged) onSwapABChanged(cfg.swapAB);
            }});
        sys.options.push_back({"storage", "Espacio disponible", "Almacenamiento de la biblioteca", SettingType::Info, false, 0, 0, 0, {}, SystemBackend::getStorageFree(cfg.portsDirectory), nullptr});
        sys.options.push_back({"temp", "Temperatura de CPU", "Temperatura del procesador", SettingType::Info, false, 0, 0, 0, {}, SystemBackend::getCpuTemp(), nullptr});
        sys.options.push_back({"ver", "Versión de Madora", "Sistema dArkOS RK3326", SettingType::Info, false, 0, 0, 0, {}, "Madora 1.0 AERO RAY · ALPHA", nullptr});
        categories.push_back(sys);

        SettingCategory quit{"quit", "Apagado y ajustes", "Apagar, reiniciar, bloqueo y usuarios", {}};
        quit.options.push_back({"poweroff", "Apagar consola", "Apagar el sistema de forma segura", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { pendingPowerAction = "poweroff"; }});
        quit.options.push_back({"reboot", "Reiniciar consola", "Reiniciar dArkOS", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { pendingPowerAction = "reboot"; }});
        quit.options.push_back({"suspend_system", "Suspender consola", "Poner el sistema en reposo", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onSuspendAnim) onSuspendAnim(); }});
        quit.options.push_back({"lock", "Bloquear pantalla", "Mostrar la pantalla de bloqueo", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onOpenLockscreen) onOpenLockscreen(); }});
        quit.options.push_back({"profile", "Cambiar usuario", "Perfiles de usuario", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onSwitchProfile) onSwitchProfile(); }});
        quit.options.push_back({"restart_ui", "Reiniciar interfaz", "Cerrar y volver a abrir Madora", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onQuitApp) onQuitApp(); }});
        quit.options.push_back({"factory_reset_ui", "Restablecer interfaz", "Volver a los ajustes iniciales de este usuario", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { factoryResetConfirm = true; }});
        categories.push_back(quit);

        SettingCategory pm{"portmaster", "PortMaster", "Ports, contenido y carátulas", {}};
        pm.options.push_back({"pm_launch", "Abrir PortMaster", "Descargar y administrar ports", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onLaunchPortMaster) onLaunchPortMaster(); }});
        pm.options.push_back({"pm_update_status", "Estado de ports", "Actualizaciones y novedades del catálogo oficial", SettingType::Info, false, 0, 0, 0, {}, portMasterStatusText, nullptr});
        pm.options.push_back({"pm_check_updates", "Buscar novedades", "Comprobar ports instalados y ports nuevos de la comunidad", SettingType::Action, false, 0, 0, 0, {}, "En segundo plano", [this]() { if (onCheckPortUpdates) onCheckPortUpdates(); }});
        pm.options.push_back({"pm_rescan", "Actualizar biblioteca", "Volver a leer ports y carátulas", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onRefreshPorts) onRefreshPorts(); }});
        pm.options.push_back({"pm_dir", "Carpeta de ports", "Ruta activa de PortMaster", SettingType::Info, false, 0, 0, 0, {}, cfg.portsDirectory, nullptr});
        pm.options.push_back({"pm_cov", "Carátulas personalizadas", "Carpeta de carátulas en EASYROMS", SettingType::Info, false, 0, 0, 0, {}, "/roms/madora/covers", nullptr});
        pm.options.push_back({"wid_dir", "Carpeta de widgets", "Imágenes personalizadas de Inicio", SettingType::Info, false, 0, 0, 0, {}, cfg.widgetsDirectory, nullptr});
        categories.push_back(pm);

        SettingCategory toolsCat{"tools", "Herramientas dArkOS", "Abrir utilidades disponibles en este sistema", {}};
        auto scannedTools = PortManager::scanTools();
        if (scannedTools.empty()) {
            toolsCat.options.push_back({"no_tools", "No se encontraron herramientas", "Se buscan scripts en las carpetas de dArkOS", SettingType::Info, false, 0, 0, 0, {}, "Vacío", nullptr});
        } else {
            for (const auto& t : scannedTools) {
                std::string cmd = t.launchCmd;
                toolsCat.options.push_back({t.id, t.title, "Abrir herramienta del sistema dArkOS", SettingType::Action, false, 0, 0, 0, {}, "",
                    [this, cmd]() { if (onLaunchTool) onLaunchTool(cmd); }});
            }
        }
        categories.push_back(toolsCat);

        auto pref = [&cfg](const std::string& id, const std::string& fallback) {
            const std::string prefix = id + "=";
            for (const auto& entry : cfg.preferences)
                if (entry.rfind(prefix, 0) == 0) return entry.substr(prefix.size());
            return fallback;
        };
        auto addSavedToggle = [&](SettingCategory& cat, const std::string& id, const std::string& label,
                                  const std::string& desc, const std::string& raKey = "") {
            bool value = pref(id, "0") == "1";
            cat.options.push_back({id, label, desc, SettingType::Toggle, value, 0, 0, 0, {}, "",
                [&cfg, this, id, raKey]() {
                    bool value = currentPreferenceValue(id);
                    savePreference(cfg, id, value ? "1" : "0");
                    if (!raKey.empty() && onRetroArchApplyResult)
                        onRetroArchApplyResult(SystemBackend::setRetroArchOption(raKey, value ? "true" : "false"));
                }});
        };
        auto addSavedCycle = [&](SettingCategory& cat, const std::string& id, const std::string& label,
                                 const std::string& desc, std::vector<std::string> choices, const std::string& raKey = "") {
            int value = 0;
            try { value = std::stoi(pref(id, "0")); } catch (...) {}
            value = std::max(0, std::min(value, static_cast<int>(choices.size()) - 1));
            cat.options.push_back({id, label, desc, SettingType::Cycle, false, value, 0, 0, std::move(choices), "",
                [&cfg, this, id, raKey]() {
                    int value = currentPreferenceIndex(id);
                    savePreference(cfg, id, std::to_string(value));
                    if (!raKey.empty() && onRetroArchApplyResult)
                        onRetroArchApplyResult(SystemBackend::setRetroArchOption(raKey, std::to_string(value)));
                }});
        };

        SettingCategory games{"games", "Juegos", "Imagen, rendimiento y funciones de emulación", {}};
        addSavedCycle(games, "game_aspect", "Relación de aspecto", "Proporción de imagen en RetroArch", {"Automática", "4:3", "16:9"}, "aspect_ratio_index");
        addSavedToggle(games, "game_integer_scale", "Escalado entero", "Evita píxeles fraccionados", "video_scale_integer");
        addSavedToggle(games, "game_bilinear", "Filtro bilineal", "Suavizado de imagen", "video_smooth");
        addSavedToggle(games, "game_shaders", "Shaders", "Activa el uso de shaders", "video_shader_enable");
        addSavedToggle(games, "game_bezels", "Biseles y decoraciones", "Activa overlays instalados", "input_overlay_enable");
        addSavedToggle(games, "game_auto_save", "Guardado automático", "Cargar y guardar el estado al salir", "savestate_auto_save");
        addSavedToggle(games, "game_incremental", "Guardados incrementales", "Mantener varios estados de guardado", "savestate_auto_index");
        addSavedToggle(games, "game_rewind", "Rewind", "Rebobinado; puede reducir el rendimiento", "rewind_enable");
        addSavedToggle(games, "game_fast_forward", "Fast Forward", "Permitir avance rápido");
        addSavedToggle(games, "game_run_ahead", "Reducción de latencia", "Run-Ahead en RetroArch", "run_ahead_enabled");
        addSavedToggle(games, "game_fps", "Contador FPS de RetroArch", "Mostrar FPS durante la emulación", "fps_show");
        games.options.push_back({"refresh_library", "Actualizar lista de juegos", "Volver a leer ports, sistemas y EASYROMS", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onRefreshPorts) onRefreshPorts(); }});
        categories.push_back(games);

        SettingCategory emulators{"emulators", "Emuladores", "Selecciona el emulador por sistema", {}};
        auto savedEmulator = [&cfg](const std::string& system) {
            const std::string prefix = "emulator_" + system + "=";
            for (const auto& entry : cfg.preferences) if (entry.rfind(prefix, 0) == 0) return entry.substr(prefix.size());
            return std::string("default");
        };
        const auto coreFiles = EmulatorManager::installedCores();
        auto coreMatchesSystem = [](const std::string& system, const std::string& core) {
            const std::unordered_map<std::string, std::vector<std::string>> compatible = {
                {"gba", {"mgba", "gpsp", "vbam"}}, {"gb", {"gambatte", "gearboy", "mgba"}},
                {"gbc", {"gambatte", "gearboy", "mgba"}}, {"snes", {"snes9x", "bsnes"}},
                {"nes", {"fceumm", "nestopia", "quicknes"}}, {"n64", {"mupen64plus"}},
                {"nds", {"melonds", "desmume"}}, {"psx", {"pcsx_rearmed", "swanstation", "mednafen_psx"}},
                {"psp", {"ppsspp"}}, {"megadrive", {"genesis_plus_gx", "picodrive"}},
                {"genesis", {"genesis_plus_gx", "picodrive"}}, {"arcade", {"fbneo", "mame"}},
                {"fbneo", {"fbneo"}}, {"mame", {"mame"}}, {"neogeo", {"fbneo", "mame"}},
                {"dreamcast", {"flycast"}}
            };
            auto found = compatible.find(system);
            if (found == compatible.end()) return false;
            return std::any_of(found->second.begin(), found->second.end(), [&](const std::string& name) { return core.find(name) != std::string::npos; });
        };
        for (const auto& system : EmulatorManager::systemDefinitions(romsRoot)) {
            const std::string dir = romsRoot + "/" + system.folder;
            if (!std::filesystem::is_directory(dir)) continue;
            std::vector<std::string> choices{"Predeterminado de dArkOS"};
            std::vector<std::string> coreValues{"default"};
            const bool hasRetroArch = !EmulatorManager::findExecutable({"retroarch", "retroarch32"}).empty();
            for (const auto& core : coreFiles) {
                if (hasRetroArch && coreMatchesSystem(system.folder, core)) {
                    choices.push_back(core.substr(0, core.find("_libretro")));
                    coreValues.push_back("core:" + core);
                }
            }
            if (system.folder == "psp" && !EmulatorManager::findPpssppLauncher().empty()) {
                choices.push_back("PPSSPP independiente");
                coreValues.push_back("ppsspp");
            }
            if (system.folder == "nds" && !EmulatorManager::findDrasticLauncher().empty()) {
                choices.push_back("Drastic");
                coreValues.push_back("drastic");
            }
            std::string current = savedEmulator(system.folder);
            if (current != "default" && current != "drastic" && current != "ppsspp" && current.rfind("core:", 0) != 0)
                current = "core:" + current; // upgrade preferences saved by older Madora builds
            auto found = std::find(coreValues.begin(), coreValues.end(), current);
            int initial = found == coreValues.end() ? 0 : static_cast<int>(found - coreValues.begin());
            const std::string id = "emulator_" + system.folder;
            emulators.options.push_back({id, system.displayName, choices.size() == 1 ? "Solo disponible la configuración del sistema" : "A cambia el emulador para este sistema", SettingType::Cycle, false, initial, 0, 0, choices, "", [&cfg, this, id, coreValues]() {
                const int idx = std::max(0, std::min(optionIntValue(id), static_cast<int>(coreValues.size()) - 1));
                const std::string value = coreValues[idx];
                const bool available = value == "default" ||
                    (value == "drastic" && !EmulatorManager::findDrasticLauncher().empty()) ||
                    (value == "ppsspp" && !EmulatorManager::findPpssppLauncher().empty()) ||
                    (value.rfind("core:", 0) == 0 && !EmulatorManager::installedCorePath(value.substr(5)).empty() &&
                     !EmulatorManager::findExecutable({"retroarch", "retroarch32"}).empty());
                if (!available) return;
                const std::string prefix = id + "=";
                cfg.preferences.erase(std::remove_if(cfg.preferences.begin(), cfg.preferences.end(), [&](const std::string& entry) { return entry.rfind(prefix, 0) == 0; }), cfg.preferences.end());
                cfg.preferences.push_back(prefix + coreValues[idx]);
                if (onSettingsChanged) onSettingsChanged();
            }});
        }
        if (emulators.options.empty()) emulators.options.push_back({"emu_none", "Sin sistemas detectados", "Agrega ROMs a EASYROMS para configurar sus emuladores", SettingType::Info, false, 0, 0, 0, {}, "", nullptr});
        categories.push_back(std::move(emulators));

        SettingCategory collections{"collections", "Colecciones de juegos", "Visibilidad, agrupación y orden de juegos", {}};
        addSavedToggle(collections, "collection_favorites", "Favoritos", "Mostrar colección automática");
        addSavedToggle(collections, "collection_recent", "Jugados recientemente", "Mostrar colección automática");
        addSavedToggle(collections, "collection_never", "Nunca jugados", "Mostrar colección automática");
        addSavedToggle(collections, "collection_multiplayer", "Multijugador", "Colecciones para 2 y 4 jugadores");
        addSavedToggle(collections, "collection_publisher", "Editor y fabricante", "Agrupar por editor o fabricante");
        collections.options.push_back({"custom_collections", "Colecciones personalizadas", "Crear/editar colecciones dinámicas desde el gestor de biblioteca", SettingType::Info, false, 0, 0, 0, {}, "Gestor de biblioteca", nullptr});
        collections.options.push_back({"system_visibility", "Visibilidad de sistemas", "Los sistemas instalados se detectan desde EASYROMS", SettingType::Info, false, 0, 0, 0, {}, "Automática", nullptr});
        addSavedCycle(collections, "collection_sort", "Orden de sistemas", "Orden de la biblioteca", {"Alfabético", "Recientes", "Personalizado"});
        addSavedCycle(collections, "collection_start", "Pantalla de inicio", "Abrir en sistema o lista", {"Sistema", "Lista"});
        addSavedToggle(collections, "collection_group", "Agrupar colecciones", "Agrupar las colecciones automáticas");
        addSavedToggle(collections, "collection_console_name", "Nombre de consola", "Mostrar consola junto al juego");
        categories.push_back(collections);

        SettingCategory controllers{"controllers", "Controles", "Asignación, jugadores y atajos", {}};
        controllers.options.push_back({"controller_config", "Configurar mando", "Usa el asistente de controles de RetroArch", SettingType::Info, false, 0, 0, 0, {}, "RetroArch", nullptr});
        addSavedCycle(controllers, "controller_players", "Orden de jugadores", "Orden de conexión", {"Automático", "Jugador 1 primero", "Jugador 2 primero"});
        addSavedToggle(controllers, "controller_activity", "Indicador de mando", "Mostrar actividad y batería si el mando lo informa");
        controllers.options.push_back({"controller_pointer", "Puntero / lightgun", "Solo para mandos y sistemas compatibles", SettingType::Info, false, 0, 0, 0, {}, "Según sistema", nullptr});
        controllers.options.push_back({"controller_hotkeys", "Atajos de juego", "FN suspende al bloqueo; FN + START cierra completamente", SettingType::Info, false, 0, 0, 0, {}, "FN / FN+START", nullptr});
        controllers.options.push_back({"controller_reconfigure", "Reconfigurar botones", "Remapeo avanzado desde RetroArch", SettingType::Info, false, 0, 0, 0, {}, "RetroArch", nullptr});
        categories.push_back(controllers);

        SettingCategory scraper{"scraper", "Scraper", "Metadatos y material gráfico de EASYROMS", {}};
        scraper.options.push_back({"scraper_source", "Fuente", "Importa metadatos locales ya consultados por EmulationStation", SettingType::Info, false, 0, 0, 0, {}, "EmulationStation", nullptr});
        scraper.options.push_back({"scraper_media", "Tipos de medios", "Carátulas, capturas, logos y vídeos guardados por EmulationStation", SettingType::Info, false, 0, 0, 0, {}, "Estructura EASYROMS", nullptr});
        scraper.options.push_back({"scraper_region", "Región e idioma", "Preferencias de búsqueda", SettingType::Info, false, 0, 0, 0, {}, cfg.language, nullptr});
        scraper.options.push_back({"scraper_mode", "Modo", "Construye un índice local sin descargar ni bloquear la interfaz", SettingType::Info, false, 0, 0, 0, {}, "Solo datos existentes", nullptr});
        scraper.options.push_back({"scraper_start", "Importar metadatos", "Lee gamelist.xml y guarda un índice en la caché de Madora", SettingType::Action, false, 0, 0, 0, {}, "Iniciar", [this]() { if (onStartScraper) onStartScraper(); }});
        scraper.options.push_back({"scraper_pause", "Pausar / reanudar", "Detiene o continúa el indexado sin afectar la imagen", SettingType::Action, false, 0, 0, 0, {}, "Cambiar estado", [this]() { if (onPauseScraper) onPauseScraper(); }});
        scraper.options.push_back({"scraper_cancel", "Cancelar importación", "Descarta el índice temporal si se cancela", SettingType::Action, false, 0, 0, 0, {}, "Cancelar", [this]() { if (onCancelScraper) onCancelScraper(); }});
        scraper.options.push_back({"scraper_folder", "Ubicación del índice", "Metadatos guardados en EASYROMS/madora/cache", SettingType::Info, false, 0, 0, 0, {}, "scraper-index.json", nullptr});
        categories.push_back(scraper);

        SettingCategory advanced{"advanced", "Sistema y opciones avanzadas", "Consola, herramientas, actualizaciones y mantenimiento", {}};
        advanced.options.push_back({"lang", "Idioma", "Idioma de la interfaz", SettingType::Cycle, false, cfg.language == "English" ? 1 : 0, 0, 0,
            {"Español", "English"}, "", [&cfg, this]() { cfg.language = optionIntValue("lang") == 1 ? "English" : "Español"; }});
        advanced.options.push_back({"swapab", "Intercambiar A y B", "Invertir confirmar y volver", SettingType::Toggle, cfg.swapAB, 0, 0, 0, {}, "",
            [&cfg, this]() {
                cfg.swapAB = optionBoolValue("swapab");
                if (onSwapABChanged) onSwapABChanged(cfg.swapAB);
            }});
        advanced.options.push_back({"fps", "Contador de FPS", "Mostrar velocidad de la interfaz", SettingType::Toggle, cfg.showFps, 0, 0, 0, {}, "",
            [&cfg, this]() { cfg.showFps = optionBoolValue("fps"); }});
        advanced.options.push_back({"custom_icon", "Cambiar icono seleccionado", "Elegir una imagen desde Archivos", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onOpenSetIcon) onOpenSetIcon(); }});
        advanced.options.push_back({"storage", "Espacio disponible", "Almacenamiento de la biblioteca", SettingType::Info, false, 0, 0, 0, {}, SystemBackend::getStorageFree(cfg.portsDirectory), nullptr});
        advanced.options.push_back({"temp", "Temperatura de CPU", "Temperatura del procesador", SettingType::Info, false, 0, 0, 0, {}, SystemBackend::getCpuTemp(), nullptr});
        const std::vector<std::string> timezones = {"America/Bogota", "America/Mexico_City", "America/Argentina/Buenos_Aires", "Europe/Madrid", "UTC"};
        int timezoneIndex = 0;
        auto timezoneIt = std::find(timezones.begin(), timezones.end(), cfg.timezone);
        if (timezoneIt != timezones.end()) timezoneIndex = static_cast<int>(timezoneIt - timezones.begin());
        advanced.options.push_back({"timezone", "Zona horaria", "Zona local de Madora", SettingType::Cycle, false, timezoneIndex, 0, 0, timezones, "", [&cfg, this, timezones]() {
            const int idx = std::max(0, std::min(optionIntValue("timezone"), static_cast<int>(timezones.size()) - 1));
            cfg.timezone = timezones[idx];
#ifdef __linux__
            setenv("TZ", cfg.timezone.c_str(), 1); tzset();
#endif
        }});
        advanced.options.push_back({"backup", "Copias de seguridad", "Los perfiles están en EASYROMS/madora/users", SettingType::Info, false, 0, 0, 0, {}, "EASYROMS/madora/users", nullptr});
        categories.push_back(advanced);

        SettingCategory software{"software", "Software", "Actualizaciones y versión instalada", {}};
        software.options.push_back({"updates", "Buscar actualizaciones", "Comprueba si hay una versión nueva de Madora", SettingType::Action, false, 0, 0, 0, {}, "Revisar", [this]() { if (onUpdateMadora) onUpdateMadora(); }});
        software.options.push_back({"software_version", "Versión actual", "Versión instalada", SettingType::Info, false, 0, 0, 0, {}, "Madora 1.0 AERO RAY · ALPHA", nullptr});
        std::string commit = softwareCommitText.empty() ? "No disponible" : softwareCommitText;
        for (const auto& path : {"/opt/madora/version.txt", "/roms/madora/version.txt", "/roms2/madora/version.txt", "/roms/EASYROMS/madora/version.txt"}) {
            if (!softwareCommitText.empty()) break;
            std::ifstream file(path);
            std::string value;
            if (file && std::getline(file, value) && !value.empty()) { commit = value.substr(0, 12); break; }
        }
        software.options.push_back({"software_commit", "Número de commit", "Identificador de esta compilación", SettingType::Info, false, 0, 0, 0, {}, commit, nullptr});
        software.options.push_back({"software_notes", "Notas de la versión", "Cambios incluidos en Madora 1.0 AERO RAY", SettingType::Action, false, 0, 0, 0, {}, "Abrir notas", [this]() {
            softwareGuidePage = 0; softwareGuideScroll = 0; softwareGuideOpen = true; startChangelogFetch();
        }});
        categories.push_back(std::move(software));

        // Match the new Stitch information architecture. Move existing options
        // intact so their callbacks and persisted values remain unchanged.
        auto findCategory = [&](const std::string& id) -> SettingCategory* {
            for (auto& category : categories) if (category.id == id) return &category;
            return nullptr;
        };
        auto mergeCategory = [&](const std::string& fromId, const std::string& intoId) {
            SettingCategory* source = findCategory(fromId);
            SettingCategory* target = findCategory(intoId);
            if (source && target && source != target)
                target->options.insert(target->options.end(),
                    std::make_move_iterator(source->options.begin()),
                    std::make_move_iterator(source->options.end()));
        };
        mergeCategory("sound", "display");
        mergeCategory("lockscreen", "ui");
        mergeCategory("advanced", "system");
        mergeCategory("collections", "games");
        mergeCategory("scraper", "games");

        auto setTitle = [&](const std::string& id, const std::string& title, const std::string& subtitle) {
            if (auto* category = findCategory(id)) {
                category->title = title;
                category->subtitle = subtitle;
            }
        };
        setTitle("display", "Pantalla y audio", "Brillo, sonido, tema, fondo y accesibilidad");
        setTitle("network", "Red y Wi-Fi", "Conexión, dirección IP y servicios de red");
        setTitle("controllers", "Controles", "Mandos, jugadores y atajos de juego");
        setTitle("ui", "Personalización", "Tema, iconos, fondo y pantalla de bloqueo");
        setTitle("portmaster", "PortMaster y ports", "Actualizaciones, novedades y material gráfico");
        setTitle("tools", "Ajustes dArkOS", "Herramientas disponibles en este sistema");
        setTitle("system", "Sistema", "Idioma, versión, actualizaciones y mantenimiento");
        setTitle("quit", "Apagado", "Suspender, reiniciar, apagar y cambiar de usuario");
        setTitle("games", "Más ajustes", "Juegos, colecciones, scraper y biblioteca");

        const std::vector<std::string> desiredOrder = {
            "display", "network", "controllers", "ui", "portmaster",
            "account", "emulators", "games", "tools", "system", "software", "quit"
        };
        std::vector<SettingCategory> ordered;
        ordered.reserve(desiredOrder.size());
        for (const auto& id : desiredOrder) {
            auto found = std::find_if(categories.begin(), categories.end(), [&](const SettingCategory& category) {
                return category.id == id;
            });
            if (found != categories.end()) ordered.push_back(std::move(*found));
        }
        categories = std::move(ordered);
    }

    bool handleAction(NavAction act, AudioManager& audio) {
        if (!anim.active) return false;
        if (anim.closing) return true;
        if (visualEditor != VisualEditor::None && editorConfig) {
            auto& cfg = *editorConfig;
            const int dx = act == NavAction::Right ? 1 : act == NavAction::Left ? -1 : 0;
            const int dy = act == NavAction::Down ? 1 : act == NavAction::Up ? -1 : 0;
            if (act == NavAction::B) { visualEditor = VisualEditor::None; audio.play("back"); return true; }
            if (visualEditor == VisualEditor::Palette) {
                editorX = std::clamp(editorX + dx, 0, 8); editorY = std::clamp(editorY + dy, 0, 7);
                if (act == NavAction::A) { cfg.accentIdx = 8 + editorY*9 + editorX; visualEditor = VisualEditor::None;
                    if (onAppearanceChanged) onAppearanceChanged(); }
            } else if (visualEditor == VisualEditor::Background) {
                editorX = std::clamp(editorX + dx, 0, 2); editorY = std::clamp(editorY + dy, 0, 1);
                if (act == NavAction::A) { cfg.lockBackgroundStyle = editorY*3 + editorX; cfg.lockscreenWallpaperPath.clear();
                    visualEditor = VisualEditor::None; if (onAppearanceChanged) onAppearanceChanged(); }
            } else {
                if (act == NavAction::L1 || act == NavAction::R1)
                    editValues[6] = std::clamp(editValues[6] + (act == NavAction::R1 ? 1 : -1), 0, 2);
                if (act == NavAction::A) editorHolding = !editorHolding;
                if (editorHolding && (dx || dy)) {
                    const int n = editorPiece * 2;
                    int x = std::clamp(editValues[n]+dx,0,2), y = std::clamp(editValues[n+1]+dy,0,3);
                    for (int i=0;i<3;++i) if (i != editorPiece && editValues[i*2+1] == y) editValues[i*2+1] = editValues[n+1];
                    editValues[n]=x; editValues[n+1]=y;
                } else if (!editorHolding && (dx || dy)) editorPiece = std::clamp(editorPiece + (dy ? dy : dx),0,2);
                if (act == NavAction::Start) {
                    cfg.lockClockX=editValues[0]; cfg.lockClockY=editValues[1]; cfg.lockDateX=editValues[2]; cfg.lockDateY=editValues[3];
                    cfg.lockNoticesX=editValues[4]; cfg.lockNoticesY=editValues[5]; cfg.lockClockSize=editValues[6];
                    visualEditor=VisualEditor::None; if (onAppearanceChanged) onAppearanceChanged();
                }
            }
            if (dx || dy) audio.play("move");
            return true;
        }

        if (softwareGuideOpen) {
            if (act == NavAction::B) {
                softwareGuideOpen = false; audio.play("back"); return true;
            }
            if (act == NavAction::Left || act == NavAction::Right) {
                softwareGuidePage = 1 - softwareGuidePage; softwareGuideScroll = 0;
                if (softwareGuidePage == 0) startChangelogFetch();
                audio.play("move"); return true;
            }
            if (act == NavAction::Up || act == NavAction::Down) {
                const auto lines = softwareGuideLines(softwareGuidePage);
                const int maxScroll = std::max(0, static_cast<int>(lines.size()) - 6);
                softwareGuideScroll = std::max(0, std::min(maxScroll, softwareGuideScroll + (act == NavAction::Down ? 1 : -1)));
                audio.play("move"); return true;
            }
            if (act == NavAction::Y && softwareGuidePage == 1) {
                softwareGuideOpen = false; audio.play("select");
                if (onUpdateMadora) onUpdateMadora();
                return true;
            }
            return true;
        }
        if (!pendingPowerAction.empty()) {
            if (act == NavAction::Left || act == NavAction::Right) {
                powerSlideTarget = act == NavAction::Right ? 1.0f : 0.0f; audio.play("move"); return true;
            }
            if (act == NavAction::A && powerSlideTarget < 1.0f) { powerSlideTarget = 1.0f; return true; }
            if (act == NavAction::A || act == NavAction::B) {
                powerSlideTarget = 0.0f;
                const std::string action = pendingPowerAction;
                pendingPowerAction.clear();
                audio.play(act == NavAction::A ? "select" : "back");
                if (act == NavAction::A) {
                    if (action == "poweroff") { if (onShutdownAnim) onShutdownAnim(); else SystemBackend::shutdownSystem(); }
                    else { if (onRebootAnim) onRebootAnim(); else SystemBackend::rebootSystem(); }
                }
            }
            return true;
        }
        if (factoryResetConfirm) {
            if (act == NavAction::A) {
                factoryResetConfirm = false;
                audio.play("select");
                if (onFactoryReset) onFactoryReset();
            } else if (act == NavAction::B) {
                factoryResetConfirm = false;
                audio.play("back");
            }
            return true;
        }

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
            case NavAction::L1:
            case NavAction::R1:
                selectedCat = (selectedCat + (act == NavAction::R1 ? 1 : (int)categories.size() - 1)) % (int)categories.size();
                selectedOpt = 0;
                editingOption = false;
                audio.play("move");
                return true;
            case NavAction::SearchCombo:
            case NavAction::Y:
                audio.play("select");
                if (onOpenSearch) onOpenSearch();
                return true;
            case NavAction::Up:
                if (!inOptionsPane) {
                    anim.close();
                    return true;
                } else if (!editingOption) {
                    if (selectedOpt == 0) inOptionsPane = false;
                    else --selectedOpt;
                }
                audio.play("move");
                return true;
            case NavAction::Down:
                if (!inOptionsPane) {
                    inOptionsPane = true;
                } else if (!editingOption) {
                    selectedOpt = std::min(std::max(0, static_cast<int>(categories[selectedCat].options.size()) - 1), selectedOpt + 1);
                }
                audio.play("move");
                return true;
            case NavAction::Right:
                if (!inOptionsPane) {
                    selectedCat = (selectedCat + 1) % (int)categories.size();
                    selectedOpt = 0;
                    audio.play("move");
                } else {
                    const auto type = categories[selectedCat].options[selectedOpt].type;
                    if (type == SettingType::Cycle || type == SettingType::Slider) adjustOption(1, audio);
                }
                return true;
            case NavAction::Left:
                if (!inOptionsPane) {
                    selectedCat = (selectedCat - 1 + (int)categories.size()) % (int)categories.size();
                    selectedOpt = 0;
                    audio.play("move");
                } else adjustOption(-1, audio);
                return true;
            case NavAction::A:
                if (!inOptionsPane) {
                    inOptionsPane = true;
                    audio.play("select");
                } else if (editingOption) {
                    editingOption = false;
                    audio.play("select");
                } else {
                    const auto type = categories[selectedCat].options[selectedOpt].type;
                    if (type == SettingType::Slider) {
                        editingOption = true;
                        audio.play("select");
                    } else {
                        activateOption(audio);
                    }
                }
                return true;
            case NavAction::B:
                audio.play("back");
                if (editingOption) {
                    editingOption = false;
                } else if (inOptionsPane) {
                    inOptionsPane = false;
                } else {
                    anim.close();
                    return true;
                }
                return true;
            default: break;
        }
        return true;
    }

    void render(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm, TTF_Font* iconFont,
                const ThemeColors& th, const std::string& assetsRoot, const std::string& clockStr = "") {
        if (!anim.active) return;
        (void)clockStr;
        float a = anim.alpha();
        MadoraDesignEngine::drawBackground(r, th);
        const float progress = std::max(0.0f, std::min(1.0f, anim.progress));
        const float u = progress - 1.0f;
        const float slide = 1.0f + 2.25f*u*u*u + 1.25f*u*u;
        const int offsetY = static_cast<int>((1.0f - slide) * 470.0f);
        const SDL_Color panel = th.darkMode ? SDL_Color{16,18,23,255} : th.bgTop;
        const SDL_Color accent = th.focusBorder;
        const SDL_Color muted = th.textMuted;
        const SDL_Color text = th.textPrimary;
        fillRoundedRect(r, 0, 0, 640, 480, 0, th.bgTop, 0.20f * progress);
        MadoraDesignEngine::drawPanel(r, 10, 10 + offsetY, 620, 460, 30, false, th,
                                      a * MadoraDesignEngine::glassOpacity(th), panel);
        if (categories.empty()) return;
        selectedCat = std::max(0, std::min(selectedCat, static_cast<int>(categories.size()) - 1));
        const auto& category = categories[selectedCat];
        // Match the reference: a single glass icon rail across the top. Keep
        // each selected icon completely inside its rounded capsule.
        constexpr int catX = 20, catY = 16, catW = 600, catH = 56, catStep = 58, catCell = 52;
        MadoraDesignEngine::drawPanel(r, catX, catY + offsetY, catW, catH, 24, false, th, a);
        const float maxCamera = std::max(0.0f, static_cast<float>(categories.size()) - 9.0f);
        const float camera = std::clamp(categoryPosition - 4.5f, 0.0f, maxCamera) * catStep;
        const SDL_Rect pillClip{catX + 6, catY + offsetY + 4, catW - 12, catH - 8};
        SDL_RenderSetClipRect(r, &pillClip);
        auto categorySymbol = [](const std::string& id) -> const char* {
            if (id == "ui") return "tune";
            if (id == "account") return "person";
            if (id == "lockscreen") return "lock";
            if (id == "display") return "brightness_6";
            if (id == "sound") return "music_note";
            if (id == "network") return "wifi";
            if (id == "system") return "settings";
            if (id == "quit") return "power_settings_new";
            if (id == "portmaster") return "sports_esports";
            if (id == "tools") return "tune";
            if (id == "games") return "videogame_asset";
            if (id == "emulators") return "videogame_asset";
            if (id == "collections") return "library_books";
            if (id == "controllers") return "sports_esports";
            if (id == "scraper") return "image";
            if (id == "advanced") return "settings";
            if (id == "software") return "update";
            return "settings";
        };
        for (int i = 0; i < static_cast<int>(categories.size()); ++i) {
            const int x = catX + 8 + i * catStep - static_cast<int>(std::lround(camera));
            if (x + catCell < pillClip.x || x > pillClip.x + pillClip.w) continue;
            const bool active = i == selectedCat;
            const int y = catY + offsetY + 6;
            if (active) {
                fillRoundedRect(r, x, y, catCell, 44, 17, accent, a);
                drawMaterialIcon(r, iconFont, categorySymbol(categories[i].id), x + catCell / 2,
                                 y + 22, th.darkMode ? SDL_Color{18,22,31,255} : SDL_Color{255,255,255,255}, a, 23);
            } else {
                // Opaque icon well prevents luminous artwork behind the rail
                // from bleeding into the fine Material glyphs.
                fillRoundedRect(r, x + 3, y + 3, catCell - 6, 38, 14,
                                th.darkMode ? SDL_Color{24,28,39,255} : SDL_Color{235,239,248,255}, a * 0.88f);
                drawMaterialIcon(r, iconFont, categorySymbol(categories[i].id), x + catCell / 2,
                                 y + 22, muted, a, 21);
            }
        }
        SDL_RenderSetClipRect(r, nullptr);
        drawText(r, fontLg, category.title, 28, 84 + offsetY, text, false, false, a);
        drawText(r, fontSm, "madora", 612, 86 + offsetY, muted, true, false, a);
        const auto& opts = category.options;
        constexpr int rowTop = 120, rowStep = 52, rowHeight = 46;
        const SDL_Rect rowsClip{20, rowTop + offsetY, 372, 316};
        SDL_RenderSetClipRect(r, &rowsClip);
        if (!opts.empty()) {
            const float focusY = rowTop + offsetY + selectionY - optionScroll * rowStep;
            fillRoundedRect(r, 20, static_cast<int>(std::lround(focusY)), 372, rowHeight, 16,
                            accent, a * (inOptionsPane ? 0.20f : 0.11f));
            MadoraDesignEngine::drawOutline(r, 20, static_cast<int>(std::lround(focusY)), 372, rowHeight, 16,
                                            inOptionsPane ? accent : th.cardBorder, a * 0.68f);
        }
        for (int i = 0; i < static_cast<int>(opts.size()); ++i) {
            int y = rowTop + offsetY + static_cast<int>(std::lround((i - optionScroll) * rowStep));
            if (y + rowHeight < rowsClip.y || y > rowsClip.y + rowsClip.h) continue;
            const float enter = std::clamp(categoryEnterTime * 3.0f - (i % 5) * 0.08f, 0.0f, 1.0f);
            y += int((1.0f-enter)*12);
            const auto& opt = opts[i];
            const bool selected = i == selectedOpt;
            if (!selected)
                fillRoundedRect(r, 20, y, 372, rowHeight, 16,
                                th.darkMode ? SDL_Color{255,255,255,255} : SDL_Color{25,31,44,255},
                                a * enter * 0.045f);
            drawTextWrapped(r, fontMd, opt.label, 34, y + 15, 226, 1, selected ? text : th.textPrimary, a * enter);
            if (opt.type == SettingType::Toggle) {
                fillRoundedRect(r, 342, y + 13, 38, 20, 10, opt.boolVal ? accent : th.textMuted, a * enter * 0.78f);
                fillRoundedRect(r, 344 + (opt.boolVal ? 16 : 0), y + 15, 16, 16, 8,
                                th.darkMode ? SDL_Color{18,22,31,255} : SDL_Color{255,255,255,255}, a * enter);
            } else if (opt.type == SettingType::Slider) {
                const float ratio = std::max(0.0f, std::min(1.0f, float(opt.intVal - opt.minVal) / std::max(1, opt.maxVal - opt.minVal)));
                fillRoundedRect(r, 288, y + 20, 62, 7, 4, th.textMuted, a * enter * 0.38f);
                const int fillW = std::max(0, static_cast<int>(62 * ratio));
                if (fillW > 0) fillRoundedRect(r, 288, y + 20, fillW, 7, 4, accent, a * enter);
                fillRoundedRect(r, 286 + fillW, y + 16, 15, 15, 8,
                                th.darkMode ? SDL_Color{245,247,255,255} : SDL_Color{26,32,44,255}, a * enter);
                drawTextRight(r, fontSm, std::to_string(opt.intVal) + "%", 382, y + 16, muted, a * enter);
            } else {
                std::string value = opt.type == SettingType::Cycle && !opt.choices.empty()
                    ? opt.choices[std::clamp(opt.intVal, 0, static_cast<int>(opt.choices.size()) - 1)]
                    : opt.type == SettingType::Info ? opt.infoText : (opt.infoText.empty() ? "Abrir" : opt.infoText);
                if (opt.type == SettingType::Cycle) {
                    fillRoundedRect(r, 282, y + 9, 98, 28, 14,
                                    th.darkMode ? SDL_Color{19,23,32,255} : SDL_Color{255,255,255,255}, a * enter * 0.88f);
                    drawText(r, fontSm, "‹", 292, y + 23, muted, true, true, a * enter);
                    drawText(r, fontSm, "›", 370, y + 23, muted, true, true, a * enter);
                    drawTextWrapped(r, fontSm, value, 305, y + 16, 52, 1,
                                    selected ? accent : text, a * enter);
                } else if (opt.type == SettingType::Action) {
                    drawText(r, fontMd, "›", 370, y + 23, muted, true, true, a * enter);
                } else if (opt.type == SettingType::Info) {
                    drawTextRight(r, fontSm, value, 382, y + 17, muted, a * enter);
                }
            }
        }
        SDL_RenderSetClipRect(r, nullptr);
        if (!opts.empty()) {
            const int idx = std::clamp(selectedOpt, 0, static_cast<int>(opts.size()) - 1);
            const auto& opt = opts[idx];
            auto optionSymbol = [](const SettingOption& item) -> const char* {
                if (item.id.find("wifi") != std::string::npos || item.id == "ip") return "wifi";
                if (item.id.find("bright") != std::string::npos || item.id.find("night") != std::string::npos) return "brightness_6";
                if (item.id.find("vol") != std::string::npos || item.id.find("bgm") != std::string::npos || item.id == "sfx") return "music_note";
                if (item.id.find("lock") != std::string::npos || item.id.find("pin") != std::string::npos) return "lock";
                if (item.id.find("theme") != std::string::npos || item.id.find("accent") != std::string::npos || item.id.find("glass") != std::string::npos) return "palette";
                if (item.id.find("emulator") != std::string::npos || item.id.find("emu_") != std::string::npos) return "videogame_asset";
                if (item.id.find("update") != std::string::npos || item.id.find("software") != std::string::npos) return "update";
                if (item.type == SettingType::Slider) return "tune";
                if (item.type == SettingType::Toggle) return "tune";
                return "settings";
            };
            std::string value;
            if (opt.type == SettingType::Toggle) value = opt.boolVal ? "Activado" : "Desactivado";
            else if (opt.type == SettingType::Slider) value = std::to_string(opt.intVal) + "%";
            else if (opt.type == SettingType::Cycle && !opt.choices.empty())
                value = opt.choices[std::clamp(opt.intVal, 0, static_cast<int>(opt.choices.size()) - 1)];
            else value = opt.infoText.empty() ? (opt.type == SettingType::Action ? "Pulsa A para abrir" : "—") : opt.infoText;

            MadoraDesignEngine::drawPanel(r, 404, 88 + offsetY, 216, 348, 26, true, th, a);
            fillRoundedRect(r, 424, 106 + offsetY, 56, 56, 18, accent, a * 0.94f);
            drawMaterialIcon(r, iconFont, optionSymbol(opt), 452, 134 + offsetY, accent, a, 28);
            drawTextWrapped(r, fontMd, opt.label, 424, 178 + offsetY, 176, 2, text, a);
            drawTextWrapped(r, fontSm, opt.description, 424, 222 + offsetY, 176, 3, muted, a);
            fillRoundedRect(r, 424, 274 + offsetY, 176, 1, 0, th.cardBorder, a * 0.55f);
            drawText(r, fontSm, "VALOR ACTUAL", 424, 290 + offsetY, muted, false, false, a);
            if (opt.type == SettingType::Slider) {
                const float ratio = std::max(0.0f, std::min(1.0f, float(opt.intVal - opt.minVal) / std::max(1, opt.maxVal - opt.minVal)));
                drawText(r, fontLg, value, 424, 315 + offsetY, accent, false, false, a);
                fillRoundedRect(r, 424, 366 + offsetY, 176, 10, 5, th.cardBorder, a * 0.5f);
                if (ratio > 0.0f) fillRoundedRect(r, 424, 366 + offsetY, std::max(10, int(176 * ratio)), 10, 5, accent, a);
                fillRoundedRect(r, 420 + int(176 * ratio), 360 + offsetY, 20, 22, 11,
                                th.darkMode ? SDL_Color{245,247,255,255} : SDL_Color{26,32,44,255}, a);
            } else {
                drawTextWrapped(r, fontMd, value, 424, 318 + offsetY, 176, 2, accent, a);
                drawTextWrapped(r, fontSm, inOptionsPane ? "◀  ▶  Ajustar" : "A  Seleccionar", 424, 368 + offsetY, 176, 1, muted, a);
            }
        }
        drawText(r, fontSm, "◀ ▶ Mover · A Elegir · B Volver", 28, 451 + offsetY, muted, false, true, a);
        drawTextRight(r, fontSm, "L1 / R1 Categorías", 612, 451 + offsetY, muted, a);
        if (visualEditor != VisualEditor::None) {
            fillRoundedRect(r, 0, 0, 640, 480, 0, th.tintOverlay, 0.85f*a);
            fillRoundedRect(r, 10, 10, 620, 460, 30, panel, a);
            const char* title = visualEditor == VisualEditor::Palette ? "Paleta de color" :
                visualEditor == VisualEditor::Background ? "Fondo de bloqueo" : "Disposición del bloqueo";
            drawText(r, fontLg, title, 32, 26, text, false, false, a);
            if (visualEditor == VisualEditor::Palette) {
                for (int row=0;row<8;++row) for (int col=0;col<9;++col) {
                    const int x=39+col*63, y=78+row*43;
                    fillRoundedRect(r,x,y,55,35,9,paletteColor(row,col),a);
                    if (row==editorY && col==editorX) MadoraDesignEngine::drawOutline(r,x-2,y-2,59,39,11,{255,255,255,255},a);
                }
            } else if (visualEditor == VisualEditor::Background) {
                const char* names[]={"Aurora","Liso","Atardecer","Océano","Cuadros","Halo"};
                const SDL_Color colors[]={{65,78,132,255},{27,30,40,255},{116,67,99,255},{17,76,106,255},{57,68,91,255},{76,62,120,255}};
                for(int i=0;i<6;++i) {
                    int x=32+(i%3)*194,y=90+(i/3)*158;
                    fillRoundedRect(r,x,y,180,144,20,colors[i],a);
                    drawText(r,fontMd,names[i],x+12,y+100,{255,255,255,255},false,false,a);
                    if(editorConfig && editorConfig->lockBackgroundStyle==i) drawText(r,fontSm,"En uso",x+12,y+12,{255,255,255,255},false,false,a);
                    if(i==editorY*3+editorX) MadoraDesignEngine::drawOutline(r,x,y,180,144,20,accent,a);
                }
            } else {
                const char* names[]={"Reloj","Fecha","Avisos"};
                for(int y=0;y<4;++y) for(int x=0;x<3;++x)
                    MadoraDesignEngine::drawOutline(r,40+x*188,78+y*84,180,76,12,muted,a*0.6f);
                for(int i=0;i<3;++i) {
                    int x=40+editValues[i*2]*188,y=78+editValues[i*2+1]*84;
                    fillRoundedRect(r,x+4,y+4,172,68,14,i==editorPiece?accent:th.cardSurface,a);
                    drawText(r,fontMd,names[i],x+90,y+38,i==editorPiece?panel:text,true,true,a);
                }
            }
            drawText(r,fontSm,visualEditor == VisualEditor::LockLayout ? "A Tomar / soltar   START Guardar   B Cancelar" : "Cruceta Mover   A Aplicar   B Cancelar",32,440,muted,false,false,a);
        }
        if (!pendingPowerAction.empty()) {
            fillRoundedRect(r, 0, 0, 640, 480, 0, SDL_Color{16,18,23,255}, 0.8f * a);
            const int shift = static_cast<int>((1.0f-powerConfirmProgress)*32);
            fillRoundedRect(r, 92, 138+shift, 456, 194, 30, panel, a);
            drawMaterialIcon(r, iconFont, "power_settings_new", 320, 170+shift, accent, a, 26);
            drawText(r, fontMd, pendingPowerAction == "poweroff" ? "¿Apagar consola?" : "¿Reiniciar consola?", 320, 208+shift, text, true, true, a);
            fillRoundedRect(r, 126, 240+shift, 388, 46, 23, th.cardSurface, a);
            fillRoundedRect(r, 132+static_cast<int>(340*powerSlide), 245+shift, 36, 36, 18, accent, a);
            drawMaterialIcon(r, iconFont, "power_settings_new", 150+static_cast<int>(340*powerSlide), 263+shift, panel, a, 18);
            drawText(r, fontSm, "A Deslizar y confirmar", 320, 263+shift, text, true, true, a);
            drawText(r, fontSm, "B Cancelar", 320, 307+shift, muted, true, true, a);
        }
        if (wifiModalOpen) {
            fillRoundedRect(r, 0, 0, 640, 480, 0, th.tintOverlay, 0.72f * a);
            int wx = 90, wy = 80, ww = 460, wh = 320;
            MadoraDesignEngine::drawPanel(r, wx, wy, ww, wh, 24, true, th, a);
            drawText(r, fontMd, "Wi-Fi Networks", wx + 24, wy + 18, th.textPrimary, false, false, a);
            for (int i = 0; i < (int)wifiList.size() && i < 5; ++i) {
                int ny = wy + 64 + i * 46;
                bool sel = (i == selectedWifi);
                if (sel) MadoraDesignEngine::drawPanel(r, wx + 16, ny, ww - 32, 40, 12, true, th, a, {226, 242, 255, 248});
                std::string label = wifiList[i].ssid + (wifiList[i].connected ? " (Connected)" : "");
                drawText(r, fontSm, label, wx + 28, ny + 11, th.textPrimary, false, false, a);
                drawText(r, fontSm, std::to_string(wifiList[i].signal) + "%", wx + ww - 64, ny + 11, th.textMuted, false, false, a);
            }
        }

        if (factoryResetConfirm) {
            fillRoundedRect(r, 0, 0, 640, 480, 0, th.tintOverlay, 0.78f * a);
            const int mx = 92, my = 156, mw = 456, mh = 168;
            MadoraDesignEngine::drawPanel(r, mx, my, mw, mh, 24, true, th, a);
            drawText(r, fontMd, "¿Restablecer la interfaz?", mx + mw / 2, my + 34, th.textPrimary, true, true, a);
            drawText(r, fontSm, "Se reinician los ajustes de este usuario.", mx + mw / 2, my + 76, th.textMuted, true, true, a);
            drawText(r, fontSm, "Tus juegos y perfiles se conservarán.", mx + mw / 2, my + 100, th.textMuted, true, true, a);
            drawText(r, fontSm, "A: Restablecer     B: Cancelar", mx + mw / 2, my + 138, th.focusBorder, true, true, a);
        }

        if (softwareGuideOpen) {
            fillRoundedRect(r, 0, 0, 640, 480, 0, th.bgTop, 0.98f * a);
            const int mx = 20, my = 12, mw = 600;
            drawText(r, fontLg, "Software", mx, my + 2, th.textPrimary, false, false, a);
            drawText(r, fontSm, "AERO RAY · ALPHA", mx, my + 34, th.textMuted, false, false, a);
            const int tabY = my + 4;
            MadoraDesignEngine::drawPanel(r, 330, tabY, 270, 38, 19, false, th, a);
            const int tabX = softwareGuidePage == 0 ? 333 : 466;
            MadoraDesignEngine::drawPanel(r, tabX, tabY + 3, 131, 32, 16, true, th, a, th.focusBorder);
            drawText(r, fontSm, "Novedades", 398, tabY + 13, softwareGuidePage == 0 ? th.textPrimary : th.textMuted, true, true, a);
            drawText(r, fontSm, "Actualizaciones", 532, tabY + 13, softwareGuidePage == 1 ? th.textPrimary : th.textMuted, true, true, a);
            fillRoundedRect(r, mx, 68, mw, 1, 0, th.cardBorder, a * 0.6f);

            std::ifstream versionFile(assetsRoot + "/release-logos/current-version.txt");
            std::string version = "1";
            if (versionFile.is_open()) { std::string loaded; if (std::getline(versionFile, loaded) && !loaded.empty()) version = loaded; }
            SDL_Texture* releaseLogo = texCache.get(r, assetsRoot + "/release-logos/v" + version + ".png");
            if (releaseLogo) { SDL_Rect logoDst{mx + mw - 76, 82, 56, 56}; SDL_RenderCopy(r, releaseLogo, nullptr, &logoDst); }

            if (softwareGuidePage == 0) {
                MadoraDesignEngine::drawPanel(r, mx, 82, mw, 82, 18, false, th, a, th.cardBg);
                drawText(r, fontMd, "Madora 1.0 AERO RAY", mx + 18, 98, th.textPrimary, false, false, a);
                drawText(r, fontSm, "Novedades y cambios de esta versión", mx + 18, 128, th.textMuted, false, false, a);
                const auto lines = softwareGuideLines(1);
                const int visible = 7;
                const int first = std::max(0, std::min(softwareGuideScroll, std::max(0, static_cast<int>(lines.size()) - visible)));
                for (int row = 0; row < visible && first + row < static_cast<int>(lines.size()); ++row) {
                    const int y = 180 + row * 34;
                    fillRoundedRect(r, mx, y, mw, 30, 10, th.cardBg, a * 0.58f);
                    drawTextWrapped(r, fontSm, lines[first + row], mx + 14, y + 7, mw - 28, 1, th.textPrimary, a);
                }
                if (!changelogFetchComplete.load()) drawText(r, fontSm, "Cargando notas de GitHub…", mx + 4, 174, th.textMuted, false, false, a);
            } else {
                std::string updateStatus = "Pulsa Y para buscar";
                for (const auto& itemCategory : categories) {
                    if (itemCategory.id != "software") continue;
                    for (const auto& itemOption : itemCategory.options)
                        if (itemOption.id == "updates" && !itemOption.infoText.empty()) updateStatus = itemOption.infoText;
                }
                MadoraDesignEngine::drawPanel(r, mx, 82, mw, 104, 18, false, th, a, th.cardBg);
                drawText(r, fontMd, updateStatus, mx + 18, 98, th.textPrimary, false, false, a);
                drawText(r, fontSm, "Versión actual: Madora 1.0 AERO RAY · ALPHA", mx + 18, 130, th.textMuted, false, false, a);
                drawText(r, fontSm, "Commit: " + softwareCommitText, mx + 18, 154, th.textMuted, false, false, a);
                const auto lines = softwareGuideLines(0);
                const int visible = 5;
                const int first = std::max(0, std::min(softwareGuideScroll, std::max(0, static_cast<int>(lines.size()) - visible)));
                for (int row = 0; row < visible && first + row < static_cast<int>(lines.size()); ++row) {
                    const int y = 204 + row * 32;
                    drawTextWrapped(r, fontSm, lines[first + row], mx + 4, y, mw - 8, 1, th.textPrimary, a);
                }
            }
            drawText(r, fontSm, softwareGuidePage == 1 ? "Y Instalar descargada / abrir tienda · ← → Sección · B Volver" : "↑ ↓ Leer notas · ← → Cambiar sección · B Volver", mx, 446, th.textMuted, false, false, a);
        }
        if (a < 0.999f)
            fillRoundedRect(r, 0, 0, 640, 480, 0, th.bgTop, (1.0f - a) * 0.72f);
    }
private:
    void startChangelogFetch() {
        if (changelogFetchStarted) return;
        changelogFetchStarted = true;
        changelogWorker = std::thread([this]() {
            std::string raw;
#ifdef __linux__
            raw = SystemBackend::runCmd("curl -fsSL --max-time 5 'https://raw.githubusercontent.com/miguelamumay1-debug/MADORA.UI/main/CHANGELOG.md'");
#endif
            if (raw.empty()) {
                for (const char* path : {"./CHANGELOG.md", "/opt/madora/CHANGELOG.md", "/roms/madora/CHANGELOG.md", "/roms2/madora/CHANGELOG.md"}) {
                    std::ifstream file(path);
                    if (file) { raw.assign(std::istreambuf_iterator<char>(file), {}); break; }
                }
            }
            std::vector<std::string> loaded;
            std::istringstream input(raw);
            std::string line;
            while (std::getline(input, line)) {
                while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
                if (line.empty()) continue;
                if (line.rfind("### ", 0) == 0) line = line.substr(4);
                else if (line.rfind("## ", 0) == 0) line = line.substr(3);
                else if (line.rfind("# ", 0) == 0) line = line.substr(2);
                else if (line.rfind("- ", 0) == 0) line = "• " + line.substr(2);
                loaded.push_back(line);
            }
            if (loaded.empty()) loaded = {"No se pudo cargar CHANGELOG.md.", "Conecta la consola o revisa el archivo local."};
            {
                std::lock_guard<std::mutex> lock(changelogMutex);
                remoteChangelogLines = std::move(loaded);
            }
            changelogFetchComplete.store(true);
        });
    }

    std::vector<std::string> softwareGuideLines(int page) {
        if (page == 0) return {
            "PREPARACIÓN PREVIA",
            "1. Respalda perfiles en EASYROMS/madora/users y copia tus partidas guardadas. Comprueba que puedes ver el respaldo.",
            "2. Conecta la consola a la corriente o carga la batería por encima del 50 %. Comprueba el indicador de batería.",
            "3. Conéctate a Wi-Fi estable y revisa que EASYROMS tenga espacio libre. Comprueba el icono de red antes de seguir.",
            "INSTALAR UNA ACTUALIZACIÓN",
            "1. En esta sección, elige Buscar y actualizar Madora. Comprueba que aparezca el proceso de actualización.",
            "2. El actualizador descarga Madora, sus recursos y las notas desde GitHub Releases. Comprueba que informe que la descarga terminó.",
            "3. Se validan y preparan los archivos; después la consola se reinicia y aplica la actualización al iniciar Madora. Comprueba que la consola reinicie por sí sola.",
            "4. No apagues ni desconectes la consola durante la descarga o instalación. Espera a que vuelva a aparecer la pantalla de Inicio.",
            "5. Comprueba que Madora abra normalmente y que la versión/notas correspondan al lanzamiento latest de GitHub.",
            "SI FALLA O PARECE BLOQUEADA",
            "Si falla la descarga: revisa el Wi-Fi y el espacio libre; vuelve a intentarlo cuando la conexión sea estable.",
            "Si sigue descargando, espera unos minutos. No fuerces el apagado mientras la consola reinicia o aplica archivos.",
            "Si Madora no vuelve a abrirse, reinicia la consola una vez. Si el problema continúa, vuelve a ejecutar el actualizador o pide ayuda con el modelo de consola y el mensaje mostrado."
        };
        if (page == 1) {
            std::lock_guard<std::mutex> lock(changelogMutex);
            if (!remoteChangelogLines.empty()) return remoteChangelogLines;
            return {"Conectando con el changelog…", "Las notas aparecerán aquí al terminar la descarga."};
        }
        return {};
    }

    bool currentPreferenceValue(const std::string& id) const {
        for (const auto& category : categories) for (const auto& option : category.options)
            if (option.id == id) return option.boolVal;
        return false;
    }
    int optionIntValue(const std::string& id) const {
        for (const auto& category : categories) for (const auto& option : category.options)
            if (option.id == id) return option.intVal;
        return 0;
    }
    bool optionBoolValue(const std::string& id) const {
        for (const auto& category : categories) for (const auto& option : category.options)
            if (option.id == id) return option.boolVal;
        return false;
    }
    int currentPreferenceIndex(const std::string& id) const {
        for (const auto& category : categories) for (const auto& option : category.options)
            if (option.id == id) return option.intVal;
        return 0;
    }
    static void savePreference(MadoraConfig& cfg, const std::string& id, const std::string& value) {
        const std::string prefix = id + "=";
        cfg.preferences.erase(std::remove_if(cfg.preferences.begin(), cfg.preferences.end(), [&](const std::string& entry) {
            return entry.rfind(prefix, 0) == 0;
        }), cfg.preferences.end());
        cfg.preferences.push_back(prefix + value);
    }

    void adjustOption(int dir, AudioManager& audio) {
        auto& opt = categories[selectedCat].options[selectedOpt];
        if (opt.type == SettingType::Slider) {
            opt.intVal = std::max(opt.minVal, std::min(opt.maxVal, opt.intVal + dir * 5));
            audio.play("move");
            if (opt.onChange) opt.onChange();
            if (onSettingsChanged) onSettingsChanged();
        } else if (opt.type == SettingType::Cycle && !opt.choices.empty()) {
            int n = (int)opt.choices.size();
            opt.intVal = (opt.intVal + dir + n) % n;
            audio.play("move");
            if (opt.onChange) opt.onChange();
            if (onSettingsChanged) onSettingsChanged();
        }
    }

    void activateOption(AudioManager& audio) {
        auto& opt = categories[selectedCat].options[selectedOpt];
        if (opt.type == SettingType::Toggle) {
            opt.boolVal = !opt.boolVal;
            audio.play("select");
            if (opt.onChange) opt.onChange();
            if (onSettingsChanged) onSettingsChanged();
        } else if (opt.type == SettingType::Cycle) {
            adjustOption(1, audio);
        } else if (opt.type == SettingType::Action) {
            audio.play("select");
            if (opt.onChange) opt.onChange();
            if (onSettingsChanged) onSettingsChanged();
        }
    }
};

} // namespace madora
