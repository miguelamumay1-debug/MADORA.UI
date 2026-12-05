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
#include <iterator>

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
    std::function<void()> onSuspendAnim;
    std::function<void()> onFactoryReset;
    std::function<void()> onOpenLockscreen;
    std::function<void()> onSwitchProfile;
    std::function<void()> onUpdateMadora;
    std::function<void(bool)> onSwapABChanged;
    std::function<void()> onAppearanceChanged;
    std::function<void()> onSettingsChanged;
    std::function<void(bool)> onRetroArchApplyResult;
    std::function<void(bool)> onAudioOutputApplyResult;
    std::function<void(int)> onIconSizeChanged;
    std::function<void(const std::string&)> onLaunchTool;

    void buildCategories(MadoraConfig& cfg, AudioManager& audio) {
        categories.clear();
        selectedCat = 0;
        selectedOpt = 0;
        inOptionsPane = false;
        editingOption = false;

        SettingCategory ui{"ui", "Interfaz", "Tema, fondo, iconos y cristal", {}};
        ui.options.push_back({"theme_mode", "Tema", "Cristal claro u oscuro", SettingType::Cycle, false, cfg.darkMode ? 1 : 0, 0, 0,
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
        ui.options.push_back({"profile_avatar", "Foto de perfil", "Elegir una imagen desde Archivos", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onOpenSetAvatar) onOpenSetAvatar(); }});
        ui.options.push_back({"glass_strength", "Opacidad del cristal", "Intensidad del vidrio esmerilado", SettingType::Slider, false, cfg.glassStrength, 0, 100, {}, "",
            [&cfg, this]() {
                cfg.glassStrength = optionIntValue("glass_strength");
                if (onAppearanceChanged) onAppearanceChanged();
            }});
        ui.options.push_back({"glass_refraction", "Refracción del cristal", "Reflejos y bordes de luz", SettingType::Slider, false, cfg.glassRefraction, 0, 100, {}, "",
            [&cfg, this]() {
                cfg.glassRefraction = optionIntValue("glass_refraction");
                if (onAppearanceChanged) onAppearanceChanged();
            }});
        ui.options.push_back({"fps", "Contador de FPS", "Mostrar velocidad de la interfaz", SettingType::Toggle, cfg.showFps, 0, 0, 0, {}, "",
            [&cfg, this]() { cfg.showFps = optionBoolValue("fps"); }});
        ui.options.push_back({"clock24", "Reloj de 24 horas", "Formato del reloj", SettingType::Toggle, cfg.clock24h, 0, 0, 0, {}, "",
            [&cfg, this]() { cfg.clock24h = optionBoolValue("clock24"); }});
        ui.options.push_back({"edithome", "Editar inicio", "Ordenar y cambiar tamaño de iconos", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onOpenEditHome) onOpenEditHome(); }});
        ui.options.push_back({"custom_icon", "Cambiar icono seleccionado", "Elegir una imagen desde Archivos", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onOpenSetIcon) onOpenSetIcon(); }});
        categories.push_back(ui);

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
        sys.options.push_back({"ver", "Versión de Madora", "Sistema dArkOS RK3326", SettingType::Info, false, 0, 0, 0, {}, "Madora 1.0", nullptr});
        categories.push_back(sys);

        SettingCategory quit{"quit", "Perfiles y energía", "Bloqueo, usuarios y controles de energía", {}};
        quit.options.push_back({"lock", "Bloquear pantalla", "Mostrar la pantalla de bloqueo", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onOpenLockscreen) onOpenLockscreen(); }});
        quit.options.push_back({"profile", "Cambiar usuario", "Perfiles de usuario", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onSwitchProfile) onSwitchProfile(); }});
        quit.options.push_back({"restart_ui", "Reiniciar interfaz", "Cerrar y volver a abrir Madora", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onQuitApp) onQuitApp(); }});
        quit.options.push_back({"suspend_system", "Suspender consola", "Poner el sistema en reposo hasta reactivarlo", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onSuspendAnim) onSuspendAnim(); }});
        quit.options.push_back({"reboot", "Reiniciar consola", "Reiniciar dArkOS", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onRebootAnim) onRebootAnim(); else SystemBackend::rebootSystem(); }});
        quit.options.push_back({"poweroff", "Apagar consola", "Apagar el sistema de forma segura", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onShutdownAnim) onShutdownAnim(); else SystemBackend::shutdownSystem(); }});
        quit.options.push_back({"factory_reset_ui", "Restablecer interfaz", "Volver a los ajustes iniciales de este usuario", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { factoryResetConfirm = true; }});
        categories.push_back(quit);

        SettingCategory pm{"portmaster", "PortMaster", "Ports, contenido y carátulas", {}};
        pm.options.push_back({"pm_launch", "Abrir PortMaster", "Descargar y administrar ports", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { if (onLaunchPortMaster) onLaunchPortMaster(); }});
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
        games.options.push_back({"ai_translate", "Traducción con IA", "Requiere integración y conexión; no disponible en esta versión", SettingType::Info, false, 0, 0, 0, {}, "No disponible", nullptr});
        games.options.push_back({"achievements", "RetroAchievements", "Cuenta y modo Hardcore desde RetroArch", SettingType::Info, false, 0, 0, 0, {}, "RetroArch", nullptr});
        games.options.push_back({"netplay", "Netplay", "Requiere núcleo y red compatibles", SettingType::Info, false, 0, 0, 0, {}, "RetroArch", nullptr});
        games.options.push_back({"bios_check", "Revisar BIOS faltantes", "Comprueba BIOS al actualizar la biblioteca", SettingType::Info, false, 0, 0, 0, {}, "Escaneo manual", nullptr});
        games.options.push_back({"per_game", "Opciones por juego/sistema", "RetroArch conserva overrides compatibles", SettingType::Info, false, 0, 0, 0, {}, "RetroArch", nullptr});
        categories.push_back(games);

        SettingCategory collections{"collections", "Colecciones", "Visibilidad, agrupación y orden de juegos", {}};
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

        SettingCategory controllers{"controllers", "Mandos", "Asignación, jugadores y atajos", {}};
        controllers.options.push_back({"controller_config", "Configurar mando", "Usa el asistente de controles de RetroArch", SettingType::Info, false, 0, 0, 0, {}, "RetroArch", nullptr});
        addSavedCycle(controllers, "controller_players", "Orden de jugadores", "Orden de conexión", {"Automático", "Jugador 1 primero", "Jugador 2 primero"});
        addSavedToggle(controllers, "controller_activity", "Indicador de mando", "Mostrar actividad y batería si el mando lo informa");
        controllers.options.push_back({"controller_pointer", "Puntero / lightgun", "Solo para mandos y sistemas compatibles", SettingType::Info, false, 0, 0, 0, {}, "Según sistema", nullptr});
        controllers.options.push_back({"controller_hotkeys", "Atajo para salir", "START + SELECT cierra el juego y vuelve al bloqueo", SettingType::Info, false, 0, 0, 0, {}, "Activo", nullptr});
        controllers.options.push_back({"controller_reconfigure", "Reconfigurar botones", "Remapeo avanzado desde RetroArch", SettingType::Info, false, 0, 0, 0, {}, "RetroArch", nullptr});
        categories.push_back(controllers);

        SettingCategory scraper{"scraper", "Scraper", "Metadatos y material gráfico de EASYROMS", {}};
        scraper.options.push_back({"scraper_source", "Fuente", "Proveedor que se usa al ejecutar EmulationStation", SettingType::Info, false, 0, 0, 0, {}, "EmulationStation / dArkOS", nullptr});
        scraper.options.push_back({"scraper_media", "Tipos de medios", "Carátulas, capturas, logos y vídeos guardados por EmulationStation", SettingType::Info, false, 0, 0, 0, {}, "Estructura EASYROMS", nullptr});
        scraper.options.push_back({"scraper_region", "Región e idioma", "Preferencias de búsqueda", SettingType::Info, false, 0, 0, 0, {}, cfg.language, nullptr});
        scraper.options.push_back({"scraper_mode", "Modo de actualización", "Actualizar todo o solo faltantes", SettingType::Info, false, 0, 0, 0, {}, "No configurado", nullptr});
        scraper.options.push_back({"scraper_game", "Buscar por juego", "Abre EmulationStation para usar su scraper integrado", SettingType::Info, false, 0, 0, 0, {}, "Usar menú de EmulationStation", nullptr});
        scraper.options.push_back({"scraper_folder", "Ubicación de medios", "Se leen desde gamelist.xml y las rutas EASYROMS", SettingType::Info, false, 0, 0, 0, {}, "Actualización de biblioteca", nullptr});
        categories.push_back(scraper);

        SettingCategory advanced{"advanced", "Sistema", "Opciones avanzadas, energía y herramientas dArkOS", {}};
        advanced.options.push_back({"system_info", "Información del sistema", "Procesador, memoria y temperatura", SettingType::Info, false, 0, 0, 0, {}, SystemBackend::getCpuTemp(), nullptr});
        advanced.options.push_back({"timezone", "Zona horaria", "Se hereda de la configuración de dArkOS", SettingType::Info, false, 0, 0, 0, {}, cfg.timezone, nullptr});
        advanced.options.push_back({"updates", "Descargar e instalar actualización", "Descarga Madora y sus recursos; aplica el paquete al reiniciar", SettingType::Action, false, 0, 0, 0, {}, "Requiere conexión Wi-Fi", [this]() { if (onUpdateMadora) onUpdateMadora(); }});
        advanced.options.push_back({"backup", "Copias de seguridad", "Los perfiles están en EASYROMS/madora/users", SettingType::Info, false, 0, 0, 0, {}, "Copia esa carpeta", nullptr});
        advanced.options.push_back({"defaults", "Restablecer interfaz", "Vuelve a los ajustes iniciales del usuario activo", SettingType::Action, false, 0, 0, 0, {}, "",
            [this]() { factoryResetConfirm = true; }});
        advanced.options.push_back({"reset_ra", "Restablecer RetroArch", "Se administra desde RetroArch/dArkOS", SettingType::Info, false, 0, 0, 0, {}, "RetroArch", nullptr});
        advanced.options.push_back({"restart_ui", "Reiniciar interfaz", "Disponible en Perfiles y energía", SettingType::Info, false, 0, 0, 0, {}, "Madora", nullptr});
        advanced.options.push_back({"restart_system", "Reiniciar sistema", "Disponible en Perfiles y energía", SettingType::Info, false, 0, 0, 0, {}, "dArkOS", nullptr});
        advanced.options.push_back({"power_off", "Apagar consola", "Disponible en Perfiles y energía", SettingType::Info, false, 0, 0, 0, {}, "dArkOS", nullptr});
        categories.push_back(advanced);

        // Keep the requested eight-section order. System, PortMaster, energy,
        // and dArkOS utilities live under the final system section.
        auto findCategory = [&](const std::string& id) -> SettingCategory* {
            for (auto& category : categories) if (category.id == id) return &category;
            return nullptr;
        };
        auto mergeIntoSystem = [&](const std::string& id) {
            SettingCategory* source = findCategory(id);
            SettingCategory* system = findCategory("advanced");
            if (source && system && source != system)
                system->options.insert(system->options.end(),
                    std::make_move_iterator(source->options.begin()),
                    std::make_move_iterator(source->options.end()));
        };
        mergeIntoSystem("display");
        mergeIntoSystem("system");
        mergeIntoSystem("quit");
        mergeIntoSystem("portmaster");
        mergeIntoSystem("tools");

        const std::vector<std::string> desiredOrder = {
            "games", "collections", "ui", "sound", "controllers", "scraper", "network", "advanced"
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
                    const int pageStart = (selectedOpt / 4) * 4;
                    if (selectedOpt >= pageStart + 2) selectedOpt -= 2;
                    else if (pageStart > 0) selectedOpt -= 2;
                }
                audio.play("move");
                return true;
            case NavAction::Down:
                if (!inOptionsPane) {
                    selectedCat = (selectedCat + 1) % (int)categories.size();
                    selectedOpt = 0;
                } else if (!editingOption) {
                    const int pageStart = (selectedOpt / 4) * 4;
                    const int pageEnd = std::min(pageStart + 4, static_cast<int>(categories[selectedCat].options.size()));
                    if (selectedOpt + 2 < static_cast<int>(categories[selectedCat].options.size())) selectedOpt += 2;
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
                    const int pageStart = (selectedOpt / 4) * 4;
                    const int pageEnd = std::min(pageStart + 4, static_cast<int>(categories[selectedCat].options.size()));
                    if (selectedOpt % 2 == 0 && selectedOpt + 1 < pageEnd) {
                        ++selectedOpt;
                        audio.play("move");
                    }
                }
                return true;
            case NavAction::Left:
                if (inOptionsPane) {
                    if (editingOption) {
                        adjustOption(-1, audio);
                    } else if (selectedOpt % 2 == 1) {
                        --selectedOpt;
                        audio.play("move");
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

    void render(SDL_Renderer* r, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm, const ThemeColors& th) {
        if (!anim.active) return;
        float a = anim.alpha();
        GlassCache::drawBackdrop(r, th);
        int offsetY = static_cast<int>((1.0f - easeOutCubic(anim.progress)) * 22.0f);

        drawText(r, fontLg, "Ajustes", 32, 62 + offsetY, th.textPrimary, false, false, a);

        int sx = 392, sy = 62 + offsetY, sw = 216, sh = 38;
        GlassCache::drawGlass(r, sx, sy, sw, sh, 19, false, th, a);
        std::string searchTxt = searchQuery.empty() ? "Buscar con FN + X" : searchQuery;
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

        const auto& opts = categories[selectedCat].options;
        const auto& category = categories[selectedCat];
        drawText(r, fontLg, category.title, 252, 101 + offsetY, th.textPrimary, false, false, a);
        drawTextWrapped(r, fontSm, category.subtitle, 254, 126 + offsetY, 350, 1, th.textMuted, a);

        // Settings content follows the supplied design: clear cards in a
        // two-column panel, with the selected setting easy to spot.
        const int columns = 2, cardW = 170, cardH = 128, gapX = 12, gapY = 12;
        const int gridX = 252, gridY = 151 + offsetY;
        const int pageStart = (selectedOpt / 4) * 4;
        for (int slot = 0; slot < 4 && pageStart + slot < static_cast<int>(opts.size()); ++slot) {
            const int i = pageStart + slot;
            const int x = gridX + (slot % columns) * (cardW + gapX);
            const int y = gridY + (slot / columns) * (cardH + gapY);
            const bool sel = inOptionsPane && i == selectedOpt;
            GlassCache::drawGlass(r, x, y, cardW, cardH, 20, sel, th, a,
                                  sel ? selTint : SDL_Color{th.cardBg.r, th.cardBg.g, th.cardBg.b, 220});
            drawTextWrapped(r, fontMd, opts[i].label, x + 14, y + 11, cardW - 28, 2, th.textPrimary, a);
            drawTextWrapped(r, fontSm, opts[i].description, x + 14, y + 48, cardW - 28, 2, th.textMuted, a);

            if (opts[i].type == SettingType::Slider) {
                const int barX = x + 14, barY = y + 92, barW = cardW - 28;
                fillRoundedRect(r, barX, barY, barW, 8, 4, th.cardBorder, a);
                const int span = std::max(1, opts[i].maxVal - opts[i].minVal);
                const int fillW = std::max(8, barW * (opts[i].intVal - opts[i].minVal) / span);
                fillRoundedRect(r, barX, barY, fillW, 8, 4, th.focusBorder, a);
                drawTextRight(r, fontSm, std::to_string(opts[i].intVal) + "%", x + cardW - 14, y + 108, th.textPrimary, a);
            } else {
                std::string value;
                if (opts[i].type == SettingType::Toggle) value = opts[i].boolVal ? "Activado" : "Desactivado";
                else if (opts[i].type == SettingType::Cycle && !opts[i].choices.empty())
                    value = opts[i].choices[opts[i].intVal % opts[i].choices.size()];
                else if (opts[i].type == SettingType::Info) value = opts[i].infoText;
                else if (opts[i].type == SettingType::Action) value = "Abrir  ›";
                drawTextWrapped(r, fontSm, value, x + 14, y + 91, cardW - 28, 2,
                                sel ? th.focusBorder : th.textPrimary, a);
            }
        }
        if (opts.size() > 4) {
            const int pages = static_cast<int>((opts.size() + 3) / 4);
            drawTextRight(r, fontSm, std::to_string(pageStart / 4 + 1) + " / " + std::to_string(pages),
                          608, 438 + offsetY, th.textMuted, a);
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

        if (factoryResetConfirm) {
            fillRoundedRect(r, 0, 0, 640, 480, 0, th.tintOverlay, 0.78f * a);
            const int mx = 92, my = 156, mw = 456, mh = 168;
            GlassCache::drawGlass(r, mx, my, mw, mh, 24, true, th, a);
            drawText(r, fontMd, "¿Restablecer la interfaz?", mx + mw / 2, my + 34, th.textPrimary, true, true, a);
            drawText(r, fontSm, "Se reinician los ajustes de este usuario.", mx + mw / 2, my + 76, th.textMuted, true, true, a);
            drawText(r, fontSm, "Tus juegos y perfiles se conservarán.", mx + mw / 2, my + 100, th.textMuted, true, true, a);
            drawText(r, fontSm, "A: Restablecer     B: Cancelar", mx + mw / 2, my + 138, th.focusBorder, true, true, a);
        }
    }

private:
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
