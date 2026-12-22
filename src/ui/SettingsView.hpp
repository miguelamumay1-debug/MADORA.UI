#pragma once
#include "DrawUtils.hpp"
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
    std::vector<SettingCategory> categories;
    int selectedCat = 0;
    int selectedOpt = 0;
    bool inOptionsPane = false;
    bool editingOption = false;
    std::string searchQuery;
    std::vector<WifiNetwork> wifiList;
    bool wifiModalOpen = false;
    int selectedWifi = 0;
    bool factoryResetConfirm = false;
    bool softwareGuideOpen = false;
    int softwareGuidePage = 0; // 0 = actualización, 1 = notas de versión
    int softwareGuideScroll = 0;
    std::string profileName;
    std::string profileAvatarPath;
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
    std::function<void(const std::string& ssid)> onConnectWifiPrompt;
    std::function<void()> onOpenEditHome;
    std::function<void()> onOpenSetAvatar;
    std::function<void()> onOpenRenameProfile;
    std::function<void()> onOpenLockScreenWallpaper;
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

    bool openCategory(const std::string& id) {
        for (int i = 0; i < static_cast<int>(categories.size()); ++i) {
            if (categories[i].id != id) continue;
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
        selectedOpt = 0;
        inOptionsPane = false;
        editingOption = false;
        profileName = cfg.activeUser;
        profileAvatarPath = cfg.avatarPath;
        lockContinuePreviewScale = cfg.lockscreenContinueScale;

        SettingCategory ui{"ui", "Interfaz de usuario", "Tema, apariencia, pantalla y energía", {}};
        ui.options.push_back({"theme_mode", "Tema", "Paleta clara u oscura", SettingType::Cycle, false, cfg.darkMode ? 1 : 0, 0, 0,
            {"Claro", "Oscuro"}, "", [&cfg, this]() {
                cfg.darkMode = (optionIntValue("theme_mode") == 1);
                if (onAppearanceChanged) onAppearanceChanged();
            }});
        ui.options.push_back({"accent_col", "Color de acento", "Borde y brillo de selección", SettingType::Cycle, false, cfg.accentIdx, 0, 0,
            {"Azul cielo", "Menta", "Coral", "Lavanda", "Ámbar"}, "", [&cfg, this]() {
                cfg.accentIdx = optionIntValue("accent_col");
                if (onAppearanceChanged) onAppearanceChanged();
            }});
        ui.options.push_back({"bg_style", "Fondo", "Estilo del fondo de pantalla", SettingType::Cycle, false, cfg.bgStyleIdx, 0, 0,
            {"Cielo", "Puro", "Menta", "Atardecer"}, "", [&cfg, this]() {
                cfg.bgStyleIdx = optionIntValue("bg_style");
                if (onAppearanceChanged) onAppearanceChanged();
            }});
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
        sys.options.push_back({"ver", "Versión de Madora", "Sistema dArkOS RK3326", SettingType::Info, false, 0, 0, 0, {}, "Madora OS 3 PITAYA", nullptr});
        categories.push_back(sys);

        SettingCategory quit{"quit", "Apagado y ajustes", "Apagar, reiniciar, bloqueo y usuarios", {}};
        quit.options.push_back({"poweroff", "Apagar consola", "Apagar el sistema de forma segura", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onShutdownAnim) onShutdownAnim(); else SystemBackend::shutdownSystem(); }});
        quit.options.push_back({"reboot", "Reiniciar consola", "Reiniciar dArkOS", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onRebootAnim) onRebootAnim(); else SystemBackend::rebootSystem(); }});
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
        std::vector<std::string> coreFiles;
#ifdef __linux__
        for (const auto& dir : {std::string("/home/ark/.config/retroarch/cores"), std::string("/opt/retroarch/cores")}) {
            std::error_code ec;
            if (std::filesystem::exists(dir, ec)) for (const auto& entry : std::filesystem::directory_iterator(dir, std::filesystem::directory_options::skip_permission_denied, ec)) {
                if (entry.is_regular_file() && entry.path().extension() == ".so") coreFiles.push_back(entry.path().filename().string());
            }
        }
#endif
        std::sort(coreFiles.begin(), coreFiles.end());
        coreFiles.erase(std::unique(coreFiles.begin(), coreFiles.end()), coreFiles.end());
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
            for (const auto& core : coreFiles) {
                if (coreMatchesSystem(system.folder, core) && core != system.retroarchCore) {
                    choices.push_back(core.substr(0, core.find("_libretro")));
                    coreValues.push_back("core:" + core);
                }
            }
            if (!system.retroarchCore.empty() && std::find(coreValues.begin(), coreValues.end(), system.retroarchCore) == coreValues.end()) {
                choices.push_back(system.retroarchCore.substr(0, system.retroarchCore.find("_libretro")));
                coreValues.push_back("core:" + system.retroarchCore);
            }
            if (system.folder == "nds" && !EmulatorManager::findDrasticLauncher().empty()) {
                choices.push_back("Drastic");
                coreValues.push_back("drastic");
            }
            std::string current = savedEmulator(system.folder);
            if (current != "default" && current != "drastic" && current.rfind("core:", 0) != 0)
                current = "core:" + current; // upgrade preferences saved by older Madora builds
            auto found = std::find(coreValues.begin(), coreValues.end(), current);
            int initial = found == coreValues.end() ? 0 : static_cast<int>(found - coreValues.begin());
            const std::string id = "emulator_" + system.folder;
            emulators.options.push_back({id, system.displayName, "Emulador para este sistema", SettingType::Cycle, false, initial, 0, 0, choices, "", [&cfg, this, id, coreValues]() {
                const int idx = std::max(0, std::min(optionIntValue(id), static_cast<int>(coreValues.size()) - 1));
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
        advanced.options.push_back({"software_guide", "Software y actualizaciones", "Preparación, pasos y solución de problemas", SettingType::Action, false, 0, 0, 0, {}, "Ver guía", [this]() {
            softwareGuidePage = 0; softwareGuideScroll = 0; softwareGuideOpen = true;
        }});
        advanced.options.push_back({"release_notes_template", "Notas de la versión", "Plantilla para publicar cada actualización", SettingType::Action, false, 0, 0, 0, {}, "Ver plantilla", [this]() {
            softwareGuidePage = 1; softwareGuideScroll = 0; softwareGuideOpen = true; startChangelogFetch();
        }});
        advanced.options.push_back({"updates", "Buscar y actualizar Madora", "Descarga y valida la versión; prepara la instalación y reinicia", SettingType::Action, false, 0, 0, 0, {}, "Requiere internet", [this]() { if (onUpdateMadora) onUpdateMadora(); }});
        advanced.options.push_back({"lang", "Idioma", "Idioma de la interfaz", SettingType::Cycle, false, cfg.language == "English" ? 1 : 0, 0, 0,
            {"Español", "English"}, "", [&cfg, this]() { cfg.language = optionIntValue("lang") == 1 ? "English" : "Español"; }});
        advanced.options.push_back({"swapab", "Intercambiar A y B", "Invertir confirmar y volver", SettingType::Toggle, cfg.swapAB, 0, 0, 0, {}, "",
            [&cfg, this]() {
                cfg.swapAB = optionBoolValue("swapab");
                if (onSwapABChanged) onSwapABChanged(cfg.swapAB);
            }});
        advanced.options.push_back({"fps", "Contador de FPS", "Mostrar velocidad de la interfaz", SettingType::Toggle, cfg.showFps, 0, 0, 0, {}, "",
            [&cfg, this]() { cfg.showFps = optionBoolValue("fps"); }});
        advanced.options.push_back({"profile_avatar", "Foto de perfil", "Elegir una imagen desde Archivos", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onOpenSetAvatar) onOpenSetAvatar(); }});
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
        advanced.options.push_back({"ver", "Versión de Madora", "Sistema dArkOS RK3326", SettingType::Info, false, 0, 0, 0, {}, "Madora OS 3 PITAYA", nullptr});
        categories.push_back(advanced);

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
        mergeCategory("ui", "lockscreen");
        mergeCategory("advanced", "system");
        mergeCategory("games", "collections");
        mergeCategory("account", "collections");
        mergeCategory("scraper", "collections");

        auto setTitle = [&](const std::string& id, const std::string& title, const std::string& subtitle) {
            if (auto* category = findCategory(id)) {
                category->title = title;
                category->subtitle = subtitle;
            }
        };
        setTitle("display", "Pantalla y audio", "Brillo, sonido, tema, fondo y accesibilidad");
        setTitle("network", "Red y Wi-Fi", "Conexión, dirección IP y servicios de red");
        setTitle("controllers", "Controles", "Mandos, jugadores y atajos de juego");
        setTitle("lockscreen", "Fondo y personalización", "Tema, iconos, fondo y pantalla de bloqueo");
        setTitle("portmaster", "PortMaster y ports", "Actualizaciones, novedades y material gráfico");
        setTitle("tools", "Ajustes dArkOS", "Herramientas disponibles en este sistema");
        setTitle("system", "Sistema y actualizaciones", "Idioma, versión, actualizaciones y mantenimiento");
        setTitle("quit", "Apagado y avanzados", "Suspender, reiniciar, apagar y cambiar de usuario");
        setTitle("collections", "Más ajustes", "Juegos, colecciones, scraper y cuenta local");

        const std::vector<std::string> desiredOrder = {
            "display", "network", "controllers", "lockscreen", "portmaster",
            "emulators", "tools", "system", "quit", "collections"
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
        if (!anim.active || anim.closing) return false;

        if (softwareGuideOpen) {
            if (act == NavAction::B) {
                softwareGuideOpen = false; audio.play("back"); return true;
            }
            if (act == NavAction::Left || act == NavAction::Right) {
                softwareGuidePage = 1 - softwareGuidePage; softwareGuideScroll = 0;
                if (softwareGuidePage == 1) startChangelogFetch();
                audio.play("move"); return true;
            }
            if (act == NavAction::Up || act == NavAction::Down) {
                const auto lines = softwareGuideLines(softwareGuidePage);
                const int maxScroll = std::max(0, static_cast<int>(lines.size()) - 6);
                softwareGuideScroll = std::max(0, std::min(maxScroll, softwareGuideScroll + (act == NavAction::Down ? 1 : -1)));
                audio.play("move"); return true;
            }
            if (act == NavAction::Y && softwareGuidePage == 0) {
                softwareGuideOpen = false; audio.play("select");
                if (onUpdateMadora) onUpdateMadora();
                return true;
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
            case NavAction::SearchCombo:
            case NavAction::Y:
                audio.play("select");
                if (onOpenSearch) onOpenSearch();
                return true;
            case NavAction::Up:
                if (!inOptionsPane) {
                    selectedCat = (selectedCat - 1 + (int)categories.size()) % (int)categories.size();
                    selectedOpt = 0;
                } else if (!editingOption) {
                    selectedOpt = std::max(0, selectedOpt - 1);
                }
                audio.play("move");
                return true;
            case NavAction::Down:
                if (!inOptionsPane) {
                    selectedCat = (selectedCat + 1) % (int)categories.size();
                    selectedOpt = 0;
                } else if (!editingOption) {
                    selectedOpt = std::min(std::max(0, static_cast<int>(categories[selectedCat].options.size()) - 1), selectedOpt + 1);
                }
                audio.play("move");
                return true;
            case NavAction::Right:
                if (!inOptionsPane) {
                    inOptionsPane = true;
                    audio.play("move");
                } else if (editingOption) {
                    adjustOption(1, audio);
                } else {
                    const auto type = categories[selectedCat].options[selectedOpt].type;
                    if (type == SettingType::Cycle || type == SettingType::Slider) { editingOption = true; adjustOption(1, audio); }
                }
                return true;
            case NavAction::Left:
                if (inOptionsPane) {
                    if (editingOption) {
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
                } else if (editingOption) {
                    editingOption = false;
                    audio.play("select");
                } else {
                    const auto type = categories[selectedCat].options[selectedOpt].type;
                    if (type == SettingType::Slider || type == SettingType::Cycle) {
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
                    return false;
                }
                return true;
            default: break;
        }
        return true;
    }

    void render(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm, TTF_Font* iconFont,
                const ThemeColors& th, const std::string& assetsRoot, const std::string& clockStr = "") {
        if (!anim.active) return;
        float a = anim.alpha();
        MadoraDesignEngine::drawBackground(r, th);
        int offsetY = static_cast<int>(anim.lift());

        // Header is exactly one 32 px grid row.
        drawMaterialIcon(r, iconFont, "arrow_back", 32, 16 + offsetY, th.textPrimary, a, 18);

        int sx = 56, sy = offsetY, sw = 304, sh = Grid640x480::HeaderHeight;
        MadoraDesignEngine::drawGridPanel(r, sx, sy, sw, sh, 16, false, th, a);
        std::string searchTxt = searchQuery.empty() ? "Buscar en ajustes (brillo, Wi-Fi, idioma...)" : searchQuery;
        drawMaterialIcon(r, iconFont, "search", sx + 16, sy + 16, th.textMuted, a, 17);
        drawText(r, fontSm, searchTxt, sx + 32, sy + 9, th.textMuted, false, false, a);

        drawMaterialIcon(r, iconFont, "brightness_6", 392, sy + 16, th.textPrimary, a, 17);
        drawMaterialIcon(r, iconFont, "wifi", 424, sy + 16, th.textPrimary, a, 17);
        drawMaterialIcon(r, iconFont, "battery_full", 456, sy + 16, th.success, a, 18);
        if (!clockStr.empty()) drawText(r, fontSm, clockStr, 488, sy + 9, th.textPrimary, false, false, a);
        SDL_Texture* accountAvatar = profileAvatarPath.empty() ? nullptr : texCache.getRounded(r, profileAvatarPath, 0.49f);
        if (accountAvatar) {
            SDL_Rect avatarDst{592, sy, 32, 32};
            SDL_RenderCopy(r, accountAvatar, nullptr, &avatarDst);
        } else {
            drawMaterialIcon(r, iconFont, "account_circle", 608, sy + 16, th.textMuted, a, 24);
        }

        const bool showLockPreview = !categories.empty() && selectedCat >= 0 && selectedCat < static_cast<int>(categories.size()) && categories[selectedCat].id == "lockscreen";
        const bool showAccount = !categories.empty() && selectedCat >= 0 && selectedCat < static_cast<int>(categories.size()) &&
            std::any_of(categories[selectedCat].options.begin(), categories[selectedCat].options.end(), [](const SettingOption& option) { return option.id == "account_avatar"; });
        const bool showScraper = !categories.empty() && selectedCat >= 0 && selectedCat < static_cast<int>(categories.size()) && categories[selectedCat].id == "scraper";

        // Left category card (col-span-4)
        int lx = 16, ly = 40 + offsetY, lw = 192, lh = 392;
        MadoraDesignEngine::drawGridPanel(r, lx, ly, lw, lh, 16, false, th, a);
        drawText(r, fontMd, "Ajustes", lx + 16, ly + 16, th.textPrimary, false, false, a);
        drawTextRight(r, fontSm, "v2.4.1", lx + lw - 16, ly + 16, th.textMuted, a);

        const int catVisible = 7;
        int catStart = std::max(0, std::min(selectedCat - catVisible + 1, static_cast<int>(categories.size()) - catVisible));
        catStart = std::max(0, catStart);
        for (int i = catStart; i < (int)categories.size() && i < catStart + catVisible; ++i) {
            int rowIdx = i - catStart;
            int iy = ly + 56 + rowIdx * 40;
            bool sel = (i == selectedCat);
            if (sel) {
                fillRoundedRect(r, lx + 8, iy + 4, lw - 16, 32, 16, {47, 111, 237, 255}, a);
            }
            const auto& id = categories[i].id;
            const char* icon = "tune";
            if (id == "account") icon = "account_circle";
            else if (id == "lockscreen") icon = "lock";
            else if (id == "display") icon = "brightness_6";
            else if (id == "sound") icon = "music_note";
            else if (id == "network") icon = "wifi";
            else if (id == "quit") icon = "power_settings_new";
            else if (id == "games" || id == "emulators" || id == "controllers") icon = "sports_esports";
            else if (id == "scraper") icon = "image";
            else if (id == "collections") icon = "library_books";
            else if (id == "portmaster") icon = "sports_esports";
            else if (id == "tools" || id == "system" || id == "advanced") icon = "settings";
            SDL_Color rowFg = sel ? SDL_Color{255, 255, 255, 255} : th.textMuted;
            drawMaterialIcon(r, iconFont, icon, lx + 24, iy + 20, rowFg, a, 16);
            drawText(r, fontSm, categories[i].title, lx + 40, iy + 12, sel ? SDL_Color{255, 255, 255, 255} : th.textPrimary, false, false, a);
        }
        fillRoundedRect(r, lx + 16, ly + lh - 40, lw - 32, 1, 0, th.cardBorder, a * 0.45f);
        drawText(r, fontSm, (profileName.empty() ? std::string("Jugador 1") : profileName) + " · Madora", lx + 16, ly + lh - 28, th.textMuted, false, false, a);
        if (categories.size() > catVisible) {
            std::string catPage = std::to_string(selectedCat + 1) + "/" + std::to_string(categories.size());
            drawTextRight(r, fontSm, catPage, lx + lw - 16, ly + lh - 28, th.textMuted, a);
        }

        if (categories.empty()) return;
        selectedCat = std::max(0, std::min(selectedCat, static_cast<int>(categories.size()) - 1));
        const auto& category = categories[selectedCat];
        if (category.options.empty()) return;
        selectedOpt = std::max(0, std::min(selectedOpt, static_cast<int>(category.options.size()) - 1));
        const auto& opts = category.options;

        // Right panel card (col-span-8)
        const int rx = 216, ry = 40 + offsetY, rw = 408, rh = 392;
        MadoraDesignEngine::drawGridPanel(r, rx, ry, rw, rh, 16, false, th, a);
        drawText(r, fontLg, category.title, rx + 16, ry + 16, th.textPrimary, false, false, a);
        drawTextWrapped(r, fontSm, category.subtitle, rx + 16, ry + 48, rw - 32, 1, th.textMuted, a);
        if (showAccount) {
            MadoraDesignEngine::drawGridPanel(r, rx + 24, ry + 72, 80, 80, 40, true, th, a);
            SDL_Texture* avatar = profileAvatarPath.empty() ? nullptr : texCache.getRounded(r, profileAvatarPath, 0.49f);
            if (avatar) { SDL_Rect dst{rx + 32, ry + 80, 64, 64}; SDL_RenderCopy(r, avatar, nullptr, &dst); }
            else drawText(r, fontLg, profileName.empty() ? "m" : profileName.substr(0, 1), rx + 64, ry + 104, th.textPrimary, true, true, a);
            drawTextWrapped(r, fontMd, "[" + profileName + "]", rx + 120, ry + 88, 216, 1, th.textPrimary, a);
            drawText(r, fontSm, "cuenta local", rx + 120, ry + 120, th.textMuted, false, false, a);
        }
        if (showLockPreview) {
            MadoraDesignEngine::drawGridPanel(r, rx + 232, ry + 8, 144, 64, 16, false, th, a);
            drawText(r, fontMd, "12:30", rx + 248, ry + 20, th.textPrimary, false, false, a);
            drawText(r, fontSm, "Continuar", rx + 304, ry + 44, th.focusBorder, true, false, a);
        }
        if (showScraper) {
            drawTextWrapped(r, fontSm, scraperProgressText, rx + 16, ry + 72, rw - 32, 1,
                            scraperRunning ? th.focusBorder : th.textMuted, a);
            const int trackX = rx + 16, trackY = ry + 88, trackW = rw - 32;
            fillRoundedRect(r, trackX, trackY, trackW, 8, 4, th.cardBorder, a);
            const int fillW = scraperRunning ? trackW * std::max(0, std::min(100, scraperProgressPercent)) / 100 : 0;
            if (fillW > 0) fillRoundedRect(r, trackX, trackY, fillW, 8, 4, th.focusBorder, a);
        }

        // Option cards inside the right panel
        const int rowX = rx + 16, rowY = (showAccount || showLockPreview) ? ry + 160 : (showScraper ? ry + 104 : ry + 80), rowW = rw - 32, rowH = 56, rowGap = 8, visibleRows = (showAccount || showLockPreview) ? 3 : (showScraper ? 4 : 5);
        const int firstOpt = std::max(0, std::min(selectedOpt - visibleRows + 1, static_cast<int>(opts.size()) - visibleRows));
        for (int slot = 0; slot < visibleRows && firstOpt + slot < static_cast<int>(opts.size()); ++slot) {
            const int i = firstOpt + slot;
            const int x = rowX;
            const int y = rowY + slot * (rowH + rowGap);
            const bool sel = inOptionsPane && i == selectedOpt;
            MadoraDesignEngine::drawGridPanel(r, x, y, rowW, rowH, 12, sel, th, a, th.cardSurface);
            drawTextWrapped(r, fontMd, opts[i].label, x + 16, y + 8, 208, 1, th.textPrimary, a);
            std::string value;
            if (opts[i].type == SettingType::Toggle) value = opts[i].boolVal ? "Activado" : "Desactivado";
            else if (opts[i].type == SettingType::Cycle && !opts[i].choices.empty()) value = opts[i].choices[opts[i].intVal % opts[i].choices.size()];
            else if (opts[i].type == SettingType::Info) value = opts[i].infoText;
            else if (opts[i].type == SettingType::Action) value = opts[i].infoText.empty() ? "Abrir ›" : opts[i].infoText;
            if (opts[i].type == SettingType::Slider) {
                const int barX = x + 224, barY = y + 40, barW = 104;
                fillRoundedRect(r, barX, barY, barW, 8, 4, th.cardBorder, a);
                const int span = std::max(1, opts[i].maxVal - opts[i].minVal);
                const int fillW = std::max(8, barW * (opts[i].intVal - opts[i].minVal) / span);
                fillRoundedRect(r, barX, barY, fillW, 8, 4, {47, 111, 237, 255}, a);
                drawTextRight(r, fontSm, std::to_string(opts[i].intVal) + "%", x + rowW - 16, y + 8, th.textPrimary, a);
            } else if (opts[i].type == SettingType::Toggle) {
                const int px = x + rowW - 64, py = y + 16;
                fillRoundedRect(r, px, py, 48, 24, 12, opts[i].boolVal ? SDL_Color{47, 111, 237, 255} : th.cardBorder, a);
                fillRoundedRect(r, opts[i].boolVal ? px + 24 : px + 4, py + 4, 16, 16, 8, {255, 255, 255, 255}, a);
            } else {
                drawTextRight(r, fontSm, value, x + rowW - 16, y + 8, sel ? th.focusBorder : th.textPrimary, a);
            }
            drawTextWrapped(r, fontSm, opts[i].description, x + 16, y + 32, 208, 1, th.textMuted, a);
        }
        if (opts.size() > visibleRows)
            drawTextRight(r, fontSm, std::to_string(firstOpt + 1) + "–" + std::to_string(std::min(firstOpt + visibleRows, static_cast<int>(opts.size()))) + " / " + std::to_string(opts.size()), rx + rw - 16, rowY - 16, th.textMuted, a);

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
            fillRoundedRect(r, 0, 0, 640, 480, 0, th.tintOverlay, 0.82f * a);
            const int mx = 12, my = 8, mw = 616, mh = 464;
            MadoraDesignEngine::drawPanel(r, mx, my, mw, mh, 24, true, th, a);
            const std::string title = softwareGuidePage == 0 ? "Software y actualizaciones" : "Plantilla de notas de versión";
            drawText(r, fontMd, title, mx + 24, my + 16, th.textPrimary, false, false, a);
            drawText(r, fontSm, softwareGuidePage == 0 ? "GUÍA PARA Madora en dArkOS" : "Madora OS 3 · PITAYA · Release Notes", mx + 24, my + 44, th.textMuted, false, false, a);
            const char* releaseSections[] = {"Novedades", "Mejoras", "Errores", "Avisos"};
            const SDL_Color releaseColors[] = {{96,155,222,255},{92,184,148,255},{230,127,114,255},{217,174,79,255}};
            for (int i = 0; i < 4; ++i) {
                const int bx = mx + 24 + i * 126;
                MadoraDesignEngine::drawPanel(r, bx, my + 66, 116, 34, 14, false, th, a);
                fillRoundedRect(r, bx + 9, my + 77, 12, 12, 6, releaseColors[i], a);
                drawText(r, fontSm, releaseSections[i], bx + 29, my + 76, th.textPrimary, false, false, a);
            }
            if (softwareGuidePage == 1) {
                std::ifstream versionFile(assetsRoot + "/release-logos/current-version.txt");
                std::string version = "1";
                if (versionFile.is_open()) { std::string loaded; if (std::getline(versionFile, loaded) && !loaded.empty()) version = loaded; }
                SDL_Texture* logo = texCache.get(r, assetsRoot + "/release-logos/v" + version + ".png");
                if (logo) { SDL_Rect logoDst{mx + mw - 94, my + 42, 70, 70}; SDL_RenderCopy(r, logo, nullptr, &logoDst); }
                drawText(r, fontSm, "Actualización " + version, mx + mw - 130, my + 116, th.textMuted, true, true, a);
            }
            drawTextRight(r, fontSm, "← / → ver guía y changelog", mx + mw - 24, my + 20, th.textMuted, a);
            const auto lines = softwareGuideLines(softwareGuidePage);
            const int visibleLineCount = 8;
            const int first = std::max(0, std::min(softwareGuideScroll, std::max(0, static_cast<int>(lines.size()) - visibleLineCount)));
            for (int row = 0; row < visibleLineCount && first + row < static_cast<int>(lines.size()); ++row) {
                const int y = my + 112 + row * 34;
                if ((first + row) == softwareGuideScroll)
                    MadoraDesignEngine::drawPanel(r, mx + 14, y - 3, mw - 28, 31, 12, true, th, a,
                                          {th.cardBg.r, th.cardBg.g, th.cardBg.b, 150});
                drawTextWrapped(r, fontSm, lines[first + row], mx + 26, y + 2, mw - 52, 2,
                                (lines[first + row].size() < 38 ? th.focusBorder : th.textPrimary), a);
            }
            if (softwareGuidePage == 1 && !changelogFetchComplete.load()) {
                drawTextRight(r, fontSm, "Cargando CHANGELOG de GitHub…", mx + mw - 24, my + 108, th.textMuted, a);
            }
            if (lines.size() > visibleLineCount) {
                drawTextRight(r, fontSm, std::to_string(first + 1) + "–" + std::to_string(std::min(first + visibleLineCount, static_cast<int>(lines.size()))) + " / " + std::to_string(lines.size()), mx + mw - 20, my + mh - 48, th.textMuted, a);
            }
            const std::string footer = softwareGuidePage == 0
                ? "↑ / ↓ leer   ·   Y descargar e instalar   ·   B cerrar"
                : "↑ / ↓ leer   ·   ← / → cambiar sección   ·   B cerrar";
            drawText(r, fontSm, footer, mx + mw / 2, my + mh - 20, th.textPrimary, true, true, a);
        }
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
