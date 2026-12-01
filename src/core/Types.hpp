#pragma once
#include <string>
#include <vector>
#include <functional>

namespace madora {

enum class ScreenState {
    BootIntro,
    Home,
    EmulatorGames,
    FolderGames,
    FolderPicker,
    MusicPlayer,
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
    Continue = 1,
    Ports = 2,
    Emulators = 3
};

enum class ItemKind {
    StoreApp,
    PortsHub,
    PortGame,
    EmulatorSystem,
    RomGame,
    SystemApp,
    CustomWidget,
    UserFolder
};

struct AppItem {
    std::string id;
    std::string title;
    std::string subtitle;
    std::string iconPath;
    std::string coverPath;
    std::string launchCmd;
    std::string systemId;
    ItemKind kind = ItemKind::PortGame;
    int spanX = 1;
    int spanY = 1;
    bool pinnedToHome = true;
};

struct UserFolder {
    std::string name;
    std::vector<std::string> itemIds;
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
    // UI & Appearance
    std::string transitionStyle = "Slide+Fade";
    std::string accentTint = "Sky Blue";
    bool darkMode = false;
    int accentIdx = 0;
    int bgStyleIdx = 0;
    std::string wallpaperPath;
    int iconSize = 1; // 0=Small, 1=Normal, 2=Large
    int screenSaverMinutes = 5;
    bool showFps = false;
    bool onScreenHelp = true;
    bool clock24h = true;

    // Sound & Music Player
    int systemVolume = 80;
    bool bgmEnabled = true;
    bool bgmInGames = true; // Keep music playing when launching apps/games
    bool uiSoundsEnabled = true;
    std::string audioOutput = "Auto";

    // Network
    bool wifiEnabled = true;
    std::string savedSsid;

    // System
    std::string language = "Español";
    bool swapAB = false;
    std::string timezone = "UTC-5";

    // Store & Paths
    std::string storeRepoUrl = "https://raw.githubusercontent.com/PortsMaster/PortMaster-New/main/ports.json";
    std::string romsRoot = "/roms";
    std::string portsDirectory = "/roms/ports";
    std::string widgetsDirectory = "/roms/madora/widgets";

    // User Data
    std::vector<std::string> pinnedIds;
    std::vector<std::string> recentIds;
    std::vector<std::string> homeOrder;
    std::vector<UserFolder> folders;
};

} // namespace madora
