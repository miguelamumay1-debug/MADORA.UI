#pragma once
#include <string>
#include <vector>
#include <functional>

namespace madora {

enum class ScreenState {
    BootIntro,
    Home,
    EmulatorGames,
    Settings,
    Store,
    Files,
    EditHome,
    OnScreenKeyboard,
    LaunchingFadeOut,
    ReturningFadeIn,
    PowerOffFadeOut,
    RebootFadeOut
};

enum class HomeFilter {
    All = 0,
    Ports = 1,
    Emulators = 2
};

enum class ItemKind {
    StoreApp,
    PortsHub,
    PortGame,
    EmulatorSystem,
    RomGame,
    SystemApp,
    CustomWidget
};

struct AppItem {
    std::string id;
    std::string title;
    std::string subtitle;
    std::string iconPath;
    std::string coverPath;
    std::string launchCmd; // .sh path for PortMaster or RetroArch/emu command
    std::string systemId;  // e.g. "gba", "snes", "psx"
    ItemKind kind = ItemKind::PortGame;
    int spanX = 1; // 1 = 1x1 card, 2 = 2x1 wide widget
    int spanY = 1;
    bool pinnedToHome = true;
};

enum class SettingType {
    Toggle,
    Cycle,
    Slider,
    Action,
    Info
};

struct SettingOption {
    std::string id;
    std::string label;
    std::string description;
    SettingType type = SettingType::Toggle;
    bool boolVal = false;
    int intVal = 0;
    int minVal = 0;
    int maxVal = 100;
    std::vector<std::string> choices;
    std::string infoText;
    std::function<void()> onChange;
};

struct SettingCategory {
    std::string id;
    std::string title;
    std::string subtitle;
    std::vector<SettingOption> options;
};

struct WifiNetwork {
    std::string ssid;
    int signal = 0;
    bool secured = true;
    bool connected = false;
};

struct StoreEntry {
    std::string id;
    std::string name;
    std::string author;
    std::string version;
    std::string description;
    std::string downloadUrl;
    std::string iconPath;
    std::string category;
    bool installed = false;
};

struct MadoraConfig {
    // UI Settings (ES equivalent)
    std::string transitionStyle = "Slide+Fade";
    std::string accentTint = "Sky Blue";
    bool darkMode = false;
    int accentIdx = 0;   // 0=Sky Blue, 1=Mint, 2=Coral, 3=Lavender, 4=Amber
    int bgStyleIdx = 0;  // 0=Default, 1=Pure, 2=Mint, 3=Sunset
    std::string wallpaperPath;
    int iconSize = 1; // 0=Small (5 cols), 1=Normal (4 cols), 2=Large (3 cols)
    int screenSaverMinutes = 5;
    bool showFps = false;
    bool onScreenHelp = true;
    bool clock24h = true;

    // Pinned emulator games / ports & custom Home order
    std::vector<std::string> pinnedIds;
    std::vector<std::string> homeOrder;

    // Sound Settings (ES equivalent)
    int systemVolume = 80;
    bool bgmEnabled = true;
    bool uiSoundsEnabled = true;
    std::string audioOutput = "Auto";

    // Network Settings (ES equivalent)
    bool wifiEnabled = true;
    std::string savedSsid;

    // System Settings (ES equivalent)
    std::string language = "Español";
    bool swapAB = false;
    std::string timezone = "UTC-5";

    // Store & Paths
    std::string storeRepoUrl = "https://raw.githubusercontent.com/PortsMaster/PortMaster-New/main/ports.json";
    std::string romsRoot = "/roms";
    std::string portsDirectory = "/roms/ports";
    std::string widgetsDirectory = "/roms/madora/widgets";
};

} // namespace madora
