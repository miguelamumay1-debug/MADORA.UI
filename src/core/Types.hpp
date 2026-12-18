#pragma once
#include <string>
#include <vector>
#include <functional>

namespace madora {

enum class ScreenState {
    BootIntro,
    Oobe,          // 6-step First-Time Setup (never shown again once done)
    ProfileSelect, // 14.png: Multi-user circular avatars (up to 9 users)
    Lockscreen,    // 11.png: Continue + push FN to Home (on screen wake)
    Home,          // 8.png / 9.png
    AppsDrawer,    // Opened by Card #0 (□□□+)
    EmulatorGames,
    FolderGames,
    FolderPicker,
    MusicPlayer,
    Settings,      // 10.png
    Store,         // 12.png
    Files,
    SuspendPrompt, // 3DS/Switch-style: "¿DESEAS SALIR DE [JUEGO]?"
    ScreenAsleep,  // Backlight off until wake -> Lockscreen
    EditHome,
    OnScreenKeyboard,
    LaunchingFadeOut,
    ResumingFadeOut,
    ReturningFadeIn,
    PowerOffFadeOut,
    RebootFadeOut,
    SystemSuspendFadeOut,
    ScreenSleepFadeOut
};

enum class HomeFilter {
    Home = 0,
    Emus = 1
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
    std::string bgPath;
    std::string logoPath;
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
    std::string category; // "games" or "apps"
    bool installed = false;
};

struct MadoraConfig {
    std::string activeUser = "m";

    // UI & Appearance
    std::string transitionStyle = "Slide+Fade";
    std::string accentTint = "Sky Blue";
    bool darkMode = false;
    int accentIdx = 0;
    int bgStyleIdx = 0;
    std::string wallpaperPath;
    std::string lockscreenWallpaperPath;
    int lockscreenDistortion = 0;
    int lockscreenClockColor = 0;
    int lockscreenOutlineStyle = 0;
    int lockscreenContinueScale = 100;
    std::string avatarPath;
    std::string profileAge = "";
    std::vector<std::string> favoriteIds;
    int iconSize = 1;

    // Display & Brightness (Section 4)
    int brightness = 85;      // 10..100
    bool nightMode = false;   // Warm blue-light filter
    int nightIntensity = 45;  // 0..100
    int contrast = 100;       // 50..150
    bool powerSaver = false;
    std::vector<std::string> preferences;

    int screenSaverMinutes = 5;
    bool showFps = false;
    bool onScreenHelp = true;
    bool clock24h = true;

    // Sound & Music Player
    int systemVolume = 80;
    bool bgmEnabled = true;
    bool bgmInGames = true;
    bool uiSoundsEnabled = true;
    std::string audioOutput = "Auto";

    // Network
    bool wifiEnabled = true;
    std::string savedSsid;

    // System
    std::string language = "Español";
    bool swapAB = false;
    std::string timezone = "America/Bogota";
    std::string pinCode; // Optional 6-digit console lock PIN

    // Store & Paths
    std::string storeRepoUrl = "https://raw.githubusercontent.com/PortsMaster/PortMaster-New/main/ports.json";
    std::string romsRoot = "/roms";
    std::string portsDirectory = "/roms/ports";
    std::string widgetsDirectory = "/roms/madora/widgets";

    // User Data (saved per-profile!)
    std::vector<std::string> pinnedIds;
    std::vector<std::string> recentIds;
    std::vector<std::string> homeOrder;
    std::vector<UserFolder> folders;
};

} // namespace madora
