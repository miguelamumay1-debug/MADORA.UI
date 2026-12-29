#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_mixer.h>
#include <vector>
#include <string>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <ctime>
#include <cstdio>
#include <unordered_map>

#ifdef __linux__
#include <cerrno>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
#endif

#include "core/Types.hpp"
#include "core/AudioManager.hpp"
#include "core/SystemBackend.hpp"
#include "core/PortManager.hpp"
#include "core/EmulatorManager.hpp"
#include "core/ScraperWorker.hpp"
#include "core/InputManager.hpp"
#include "core/SessionManager.hpp"
#include "ui/Animations.hpp"
#include "ui/DrawUtils.hpp"
#include "ui/TextureCache.hpp"
#include "ui/HomeView.hpp"
#include "ui/SettingsView.hpp"
#include "ui/FileBrowserView.hpp"
#include "ui/MusicPlayerView.hpp"
#include "ui/ShopView.hpp"
#include "ui/LockAndProfileView.hpp"
#include "ui/KeyboardModal.hpp"

using namespace madora;
namespace fs = std::filesystem;

static std::string findAssetsRoot() {
    if (fs::exists("./assets")) return "./assets";
    if (fs::exists("/opt/madora/assets")) return "/opt/madora/assets";
    return "../assets";
}

static std::string findFontPath(const std::string& assetsRoot, bool bold) {
    const std::vector<std::string> localCandidates = bold
        ? std::vector<std::string>{assetsRoot + "/fonts/Poppins-Bold.ttf", assetsRoot + "/fonts/Agrandir-Bold.otf", assetsRoot + "/fonts/Agrandir Bold.otf", assetsRoot + "/fonts/madora-bold.ttf", assetsRoot + "/fonts/madora.ttf"}
        : std::vector<std::string>{assetsRoot + "/fonts/Poppins-Regular.ttf", assetsRoot + "/fonts/Agrandir-Regular.otf", assetsRoot + "/fonts/Agrandir Regular.otf", assetsRoot + "/fonts/madora-regular.ttf", assetsRoot + "/fonts/madora.ttf"};
    for (const auto& path : localCandidates) if (fs::exists(path)) return path;
    const std::vector<std::string> candidates = bold
        ? std::vector<std::string>{"/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", "C:/Windows/Fonts/seguisb.ttf", "C:/Windows/Fonts/arialbd.ttf"}
        : std::vector<std::string>{"/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf", "C:/Windows/Fonts/segoeui.ttf", "C:/Windows/Fonts/arial.ttf"};
    for (const auto& p : candidates) {
        if (fs::exists(p)) return p;
    }
    return "";
}

static std::string resolveUsersDir(const std::string& romsRoot) {
#ifdef __linux__
    std::string dir = romsRoot + "/madora/users";
    std::error_code ec;
    fs::create_directories(dir, ec);
    std::ofstream test(dir + "/.write_test", std::ios::app);
    if (test.is_open()) {
        test.close();
        fs::remove(dir + "/.write_test", ec);
        return dir;
    }
    const char* home = std::getenv("HOME");
    if (home) {
        std::string hDir = std::string(home) + "/.config/madora/users";
        fs::create_directories(hDir, ec);
        return hDir;
    }
    fs::create_directories("./users", ec);
    return "./users";
#else
    (void)romsRoot;
    std::error_code ec;
    fs::create_directories("./users", ec);
    return "./users";
#endif
}

static std::vector<std::string> scanUsers(const std::string& usersDir) {
    std::vector<std::string> users;
    std::error_code ec;
    if (!fs::exists(usersDir, ec) || ec) return users;
    fs::directory_iterator it(usersDir, ec), end;
    while (!ec && it != end) {
        if (it->is_regular_file(ec) && !ec && it->path().extension() == ".cfg") {
            const auto name = it->path().stem().string();
            if (!name.empty() && std::all_of(name.begin(), name.end(), [](unsigned char c) {
                return std::isalnum(c) || c == '_' || c == '-';
            })) users.push_back(name);
        }
        it.increment(ec);
    }
    std::sort(users.begin(), users.end());
    users.erase(std::unique(users.begin(), users.end()), users.end());
    if (users.size() > LockAndProfileView::MAX_USERS) users.resize(LockAndProfileView::MAX_USERS);
    return users;
}

static std::string normalizeUserName(const std::string& raw) {
    std::string out;
    for (unsigned char c : raw) {
        if (out.size() == 16) break;
        if (std::isalnum(c) || c == '_' || c == '-') out.push_back(static_cast<char>(c));
    }
    return out;
}

static std::unordered_map<std::string, std::string> scanUserAvatars(
        const std::string& usersDir, const std::vector<std::string>& users) {
    std::unordered_map<std::string, std::string> avatars;
    for (const auto& user : users) {
        std::ifstream f(usersDir + "/" + user + ".cfg");
        std::string line;
        while (std::getline(f, line)) {
            if (line.rfind("avatar=", 0) == 0) {
                const std::string path = line.substr(7);
                if (fs::exists(path)) avatars[user] = path;
                break;
            }
        }
    }
    return avatars;
}

static void loadConfig(MadoraConfig& cfg, int& trackIdx, const std::string& path) {
    cfg.pinCode.clear();
    std::ifstream f(path);
    if (!f.is_open()) return;
    cfg.pinnedIds.clear();
    cfg.recentIds.clear();
    cfg.favoriteIds.clear();
    cfg.homeOrder.clear();
    cfg.folders.clear();
    std::string line;
    while (std::getline(f, line)) {
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
        auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string k = line.substr(0, eq);
        std::string v = line.substr(eq + 1);
        try {
            if (k == "darkMode") cfg.darkMode = (v == "1");
            else if (k == "language") cfg.language = (v == "English") ? "English" : "Español";
            else if (k == "accentIdx") cfg.accentIdx = std::clamp(std::stoi(v), 0, 79);
            else if (k == "bgStyleIdx") cfg.bgStyleIdx = std::max(0, std::min(3, std::stoi(v)));
            else if (k == "glassTransparency") cfg.glassTransparency = std::clamp(std::stoi(v), 20, 80);
            else if (k == "homeLayout") cfg.homeLayout = std::max(0, std::min(2, std::stoi(v)));
            else if (k == "wallpaper") cfg.wallpaperPath = v;
            else if (k == "lockscreenWallpaper") cfg.lockscreenWallpaperPath = v;
            else if (k == "lockscreenDistortion") cfg.lockscreenDistortion = std::max(0, std::min(3, std::stoi(v)));
            else if (k == "lockscreenClockColor") cfg.lockscreenClockColor = std::max(0, std::min(4, std::stoi(v)));
            else if (k == "lockscreenOutlineStyle") cfg.lockscreenOutlineStyle = std::max(0, std::min(2, std::stoi(v)));
            else if (k == "lockscreenContinueScale") cfg.lockscreenContinueScale = std::max(75, std::min(130, std::stoi(v)));
            else if (k == "lockBackgroundStyle") cfg.lockBackgroundStyle = std::clamp(std::stoi(v), 0, 5);
            else if (k == "lockClockSize") cfg.lockClockSize = std::clamp(std::stoi(v), 0, 2);
            else if (k == "lockClockX") cfg.lockClockX = std::clamp(std::stoi(v), 0, 2);
            else if (k == "lockClockY") cfg.lockClockY = std::clamp(std::stoi(v), 0, 3);
            else if (k == "lockDateX") cfg.lockDateX = std::clamp(std::stoi(v), 0, 2);
            else if (k == "lockDateY") cfg.lockDateY = std::clamp(std::stoi(v), 0, 3);
            else if (k == "lockNoticesX") cfg.lockNoticesX = std::clamp(std::stoi(v), 0, 2);
            else if (k == "lockNoticesY") cfg.lockNoticesY = std::clamp(std::stoi(v), 0, 3);
            else if (k == "pinCode" && v.size() == 6 && std::all_of(v.begin(), v.end(), [](unsigned char c) { return c >= '0' && c <= '9'; })) cfg.pinCode = v;
            else if (k == "avatar") cfg.avatarPath = v;
            else if (k == "timezone") cfg.timezone = v;
            else if (k == "profileAge") cfg.profileAge = v;
            else if (k == "favorite" && !v.empty()) cfg.favoriteIds.push_back(v);
            else if (k == "iconSize") cfg.iconSize = std::max(0, std::min(2, std::stoi(v)));
            else if (k == "screenSaverMinutes") cfg.screenSaverMinutes = std::max(0, std::min(60, std::stoi(v)));
            else if (k == "brightness") cfg.brightness = std::max(10, std::min(100, std::stoi(v)));
            else if (k == "nightMode") cfg.nightMode = (v == "1");
            else if (k == "nightIntensity") cfg.nightIntensity = std::max(0, std::min(100, std::stoi(v)));
            else if (k == "contrast") cfg.contrast = std::max(50, std::min(150, std::stoi(v)));
            else if (k == "powerSaver") cfg.powerSaver = (v == "1");
            else if (k.rfind("pref_", 0) == 0) cfg.preferences.push_back(k.substr(5) + "=" + v);
            else if (k == "volume") cfg.systemVolume = std::max(0, std::min(100, std::stoi(v)));
            else if (k == "bgm") cfg.bgmEnabled = (v == "1");
            else if (k == "bgmInGames") cfg.bgmInGames = (v == "1");
            else if (k == "sfx") cfg.uiSoundsEnabled = (v == "1");
            else if (k == "clock24") cfg.clock24h = (v == "1");
            else if (k == "swapAB") cfg.swapAB = (v == "1");
            else if (k == "track") trackIdx = std::max(0, std::stoi(v));
            else if (k == "pinned" && !v.empty()) cfg.pinnedIds.push_back(v);
            else if (k == "recent" && !v.empty()) cfg.recentIds.push_back(v);
            else if (k == "order" && !v.empty()) cfg.homeOrder.push_back(v);
            else if (k == "folder" && !v.empty()) {
                auto bar = v.find('|');
                if (bar != std::string::npos) {
                    UserFolder uf;
                    uf.name = v.substr(0, bar);
                    std::stringstream ss(v.substr(bar + 1));
                    std::string id;
                    while (std::getline(ss, id, ',')) {
                        if (!id.empty()) uf.itemIds.push_back(id);
                    }
                    cfg.folders.push_back(uf);
                }
            }
        } catch (...) {}
    }
}

static void saveConfig(const MadoraConfig& cfg, int trackIdx, const std::string& path) {
    std::ofstream f(path, std::ios::trunc);
    if (!f.is_open()) return;
    f << "darkMode=" << (cfg.darkMode ? 1 : 0) << "\n";
    f << "language=" << cfg.language << "\n";
    f << "accentIdx=" << cfg.accentIdx << "\n";
    f << "bgStyleIdx=" << cfg.bgStyleIdx << "\n";
    f << "glassTransparency=" << cfg.glassTransparency << "\n";
    f << "homeLayout=" << cfg.homeLayout << "\n";
    f << "wallpaper=" << cfg.wallpaperPath << "\n";
    f << "lockscreenWallpaper=" << cfg.lockscreenWallpaperPath << "\n";
    f << "lockscreenDistortion=" << cfg.lockscreenDistortion << "\n";
    f << "lockscreenClockColor=" << cfg.lockscreenClockColor << "\n";
    f << "lockscreenOutlineStyle=" << cfg.lockscreenOutlineStyle << "\n";
    f << "lockscreenContinueScale=" << cfg.lockscreenContinueScale << "\n";
    f << "lockBackgroundStyle=" << cfg.lockBackgroundStyle << "\n";
    f << "lockClockSize=" << cfg.lockClockSize << "\n";
    f << "lockClockX=" << cfg.lockClockX << "\n" << "lockClockY=" << cfg.lockClockY << "\n";
    f << "lockDateX=" << cfg.lockDateX << "\n" << "lockDateY=" << cfg.lockDateY << "\n";
    f << "lockNoticesX=" << cfg.lockNoticesX << "\n" << "lockNoticesY=" << cfg.lockNoticesY << "\n";
    f << "pinCode=" << cfg.pinCode << "\n";
    f << "avatar=" << cfg.avatarPath << "\n";
    f << "timezone=" << cfg.timezone << "\n";
    f << "profileAge=" << cfg.profileAge << "\n";
    f << "iconSize=" << cfg.iconSize << "\n";
    f << "screenSaverMinutes=" << cfg.screenSaverMinutes << "\n";
    f << "brightness=" << cfg.brightness << "\n";
    f << "nightMode=" << (cfg.nightMode ? 1 : 0) << "\n";
    f << "nightIntensity=" << cfg.nightIntensity << "\n";
    f << "contrast=" << cfg.contrast << "\n";
    f << "powerSaver=" << (cfg.powerSaver ? 1 : 0) << "\n";
    for (const auto& pref : cfg.preferences) f << "pref_" << pref << "\n";
    f << "volume=" << cfg.systemVolume << "\n";
    f << "bgm=" << (cfg.bgmEnabled ? 1 : 0) << "\n";
    f << "bgmInGames=" << (cfg.bgmInGames ? 1 : 0) << "\n";
    f << "sfx=" << (cfg.uiSoundsEnabled ? 1 : 0) << "\n";
    f << "clock24=" << (cfg.clock24h ? 1 : 0) << "\n";
    f << "swapAB=" << (cfg.swapAB ? 1 : 0) << "\n";
    f << "track=" << trackIdx << "\n";
    for (const auto& id : cfg.pinnedIds) f << "pinned=" << id << "\n";
    for (const auto& id : cfg.favoriteIds) f << "favorite=" << id << "\n";
    for (const auto& id : cfg.recentIds) f << "recent=" << id << "\n";
    for (const auto& id : cfg.homeOrder) f << "order=" << id << "\n";
    for (const auto& uf : cfg.folders) {
        f << "folder=" << uf.name << "|";
        for (size_t i = 0; i < uf.itemIds.size(); ++i) {
            if (i > 0) f << ",";
            f << uf.itemIds[i];
        }
        f << "\n";
    }
    f.flush();
}

static std::string findPortMasterScript() {
    const char* paths[] = {
        "/opt/system/Tools/PortMaster/PortMaster.sh",
        "/opt/system/Tools/PortMaster.sh",
        "/opt/tools/PortMaster/PortMaster.sh",
        "/roms/ports/PortMaster/PortMaster.sh",
        "/roms2/ports/PortMaster/PortMaster.sh",
        "/roms/ports/PortMaster.sh",
        "/roms2/ports/PortMaster.sh",
        "/roms/tools/PortMaster/PortMaster.sh",
        "/roms2/tools/PortMaster/PortMaster.sh",
        "/mnt/SDCARD/Apps/PortMaster/PortMaster.sh",
        "/mnt/SDCARD/Persistent/portmaster/PortMaster/PortMaster.sh"
    };
    for (const char* p : paths) {
        if (fs::is_regular_file(p)) return p;
    }

    // PortMaster.sh launches the installed UI. Do not match Install.PortMaster.sh
    // or another setup script just because its name contains "PortMaster".
    for (const auto& tool : PortManager::scanTools()) {
        std::string stem = fs::path(tool.launchCmd).stem().string();
        std::transform(stem.begin(), stem.end(), stem.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
        if (stem == "portmaster" && fs::is_regular_file(tool.launchCmd)) return tool.launchCmd;
    }
    return "";
}

static SDL_Texture* captureSoftBlur(SDL_Renderer* renderer) {
    constexpr int sourceW = 640, sourceH = 480, block = 4;
    constexpr int outW = sourceW / block, outH = sourceH / block;
    std::vector<Uint32> source(static_cast<size_t>(sourceW) * sourceH);
    if (SDL_RenderReadPixels(renderer, nullptr, SDL_PIXELFORMAT_RGBA32, source.data(), sourceW * 4) != 0)
        return nullptr;

    SDL_Surface* small = SDL_CreateRGBSurfaceWithFormat(0, outW, outH, 32, SDL_PIXELFORMAT_RGBA32);
    if (!small) return nullptr;
    Uint32* dst = static_cast<Uint32*>(small->pixels);
    SDL_PixelFormat* sourceFormat = SDL_AllocFormat(SDL_PIXELFORMAT_RGBA32);
    if (!sourceFormat) { SDL_FreeSurface(small); return nullptr; }
    for (int y = 0; y < outH; ++y) {
        for (int x = 0; x < outW; ++x) {
            unsigned int r = 0, g = 0, b = 0, a = 0;
            for (int sy = 0; sy < block; ++sy) {
                for (int sx = 0; sx < block; ++sx) {
                    Uint8 pr, pg, pb, pa;
                    SDL_GetRGBA(source[static_cast<size_t>(y * block + sy) * sourceW + x * block + sx],
                                sourceFormat, &pr, &pg, &pb, &pa);
                    r += pr; g += pg; b += pb; a += pa;
                }
            }
            dst[y * (small->pitch / 4) + x] = SDL_MapRGBA(small->format,
                static_cast<Uint8>(r / (block * block)), static_cast<Uint8>(g / (block * block)),
                static_cast<Uint8>(b / (block * block)), static_cast<Uint8>(a / (block * block)));
        }
    }
    // A small Gaussian pass avoids a blocky, pixelated look when the snapshot
    // is enlarged back to the display. This runs only once per transition.
    std::vector<Uint32> downsampled(static_cast<size_t>(outW) * outH);
    for (int y = 0; y < outH; ++y)
        std::copy_n(dst + y * (small->pitch / 4), outW, downsampled.data() + y * outW);
    constexpr int kernel[3] = {1, 2, 1};
    for (int y = 0; y < outH; ++y) {
        for (int x = 0; x < outW; ++x) {
            unsigned int r = 0, g = 0, b = 0, a = 0;
            for (int ky = -1; ky <= 1; ++ky) {
                const int sy = std::clamp(y + ky, 0, outH - 1);
                for (int kx = -1; kx <= 1; ++kx) {
                    const int sx = std::clamp(x + kx, 0, outW - 1);
                    Uint8 pr, pg, pb, pa;
                    SDL_GetRGBA(downsampled[static_cast<size_t>(sy) * outW + sx], small->format,
                                &pr, &pg, &pb, &pa);
                    const unsigned int weight = kernel[ky + 1] * kernel[kx + 1];
                    r += pr * weight; g += pg * weight; b += pb * weight; a += pa * weight;
                }
            }
            dst[y * (small->pitch / 4) + x] = SDL_MapRGBA(small->format,
                static_cast<Uint8>(r / 16), static_cast<Uint8>(g / 16),
                static_cast<Uint8>(b / 16), static_cast<Uint8>(a / 16));
        }
    }
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "best");
    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, small);
    SDL_FreeFormat(sourceFormat);
    SDL_FreeSurface(small);
    if (texture) SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
    return texture;
}

int main(int argc, char* argv[]) {
    (void)argc; (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) < 0) {
        return 1;
    }
    IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
    if (TTF_Init() < 0) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL_ttf initialization failed: %s", TTF_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    bool rendererVsync = false;
    auto createWindowAndRenderer = [&]() {
        SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "best");
        int windowWidth = 640, windowHeight = 480;
        Uint32 windowFlags = SDL_WINDOW_SHOWN | SDL_WINDOW_ALLOW_HIGHDPI;
        SDL_DisplayMode nativeMode{};
        if (SDL_GetCurrentDisplayMode(0, &nativeMode) == 0 && nativeMode.w >= 720 && nativeMode.h >= 540) {
            // Render at the display's real mode when it exceeds the R36S panel;
            // the 640x480 handheld remains pixel-aligned at its native resolution.
            windowWidth = nativeMode.w;
            windowHeight = nativeMode.h;
            windowFlags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
        }
        window = SDL_CreateWindow(
            "Madora 1.0 AERO RAY · Alpha",
            SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
            windowWidth, windowHeight,
            windowFlags
        );
        if (!window) {
            SDL_LogError(SDL_LOG_CATEGORY_VIDEO, "Window creation failed: %s", SDL_GetError());
            return;
        }
        renderer = SDL_CreateRenderer(
            window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
        );
        if (!renderer) renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
        if (!renderer) {
            SDL_LogError(SDL_LOG_CATEGORY_RENDER, "Renderer creation failed: %s", SDL_GetError());
            return;
        }
        SDL_RendererInfo rendererInfo{};
        if (SDL_GetRendererInfo(renderer, &rendererInfo) == 0)
            rendererVsync = (rendererInfo.flags & SDL_RENDERER_PRESENTVSYNC) != 0;
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_RenderSetLogicalSize(renderer, 640, 480);
    };
    createWindowAndRenderer();

    std::string assetsRoot = findAssetsRoot();
    std::string boldFontPath = findFontPath(assetsRoot, true);
    std::string regularFontPath = findFontPath(assetsRoot, false);
    TTF_Font* fontLg = TTF_OpenFont(boldFontPath.c_str(), 28);
    TTF_Font* fontMd = TTF_OpenFont(regularFontPath.c_str(), 18);
    TTF_Font* fontSm = TTF_OpenFont(regularFontPath.c_str(), 14);
    const std::string materialIconsPath = assetsRoot + "/fonts/MaterialIcons-Regular.ttf";
    TTF_Font* iconFont = TTF_OpenFont(materialIconsPath.c_str(), 24);
    if (!fontLg || !fontMd || !fontSm) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Font load failed (bold='%s', regular='%s'): %s",
                     boldFontPath.c_str(), regularFontPath.c_str(), TTF_GetError());
        if (fontLg) TTF_CloseFont(fontLg);
        if (fontMd) TTF_CloseFont(fontMd);
        if (fontSm) TTF_CloseFont(fontSm);
        if (iconFont) TTF_CloseFont(iconFont);
        TTF_Quit();
        SDL_Quit();
        return 1;
    }

    MadoraConfig cfg;
    if (fs::exists("/roms2") && !fs::exists("/roms/ports")) {
        cfg.romsRoot = "/roms2";
        cfg.portsDirectory = "/roms2/ports";
        cfg.widgetsDirectory = "/roms2/madora/widgets";
    }
    if (fs::exists("./ports")) cfg.portsDirectory = "./ports";
    if (fs::exists(assetsRoot + "/widgets")) cfg.widgetsDirectory = assetsRoot + "/widgets";

    std::string usersDir = resolveUsersDir(cfg.romsRoot);
    std::string oobeFlagPath = fs::path(usersDir).parent_path().string() + "/oobe.flag";
    std::vector<std::string> usersList = scanUsers(usersDir);
    bool isFirstBoot = !fs::exists(oobeFlagPath);
    if (usersList.empty()) usersList.push_back("m");
    auto userAvatarPaths = scanUserAvatars(usersDir, usersList);
    cfg.activeUser = usersList[0];
    std::string cfgPath = usersDir + "/" + cfg.activeUser + ".cfg";

    int savedTrackIdx = 0;
    if (!isFirstBoot) loadConfig(cfg, savedTrackIdx, cfgPath);
#ifdef __linux__
    if (!cfg.timezone.empty()) { setenv("TZ", cfg.timezone.c_str(), 1); tzset(); }
#endif

    SystemBackend::setBrightness(cfg.brightness);
    SystemBackend::setPowerSaver(cfg.powerSaver);

    AudioManager audio;
    audio.currentTrackIdx = savedTrackIdx;
    audio.bgmInGames = cfg.bgmInGames;
    audio.init(assetsRoot, cfg.romsRoot);
    audio.setMasterVolume(cfg.systemVolume);
    audio.setBgmEnabled(cfg.bgmEnabled);
    audio.setSfxEnabled(cfg.uiSoundsEnabled);
    audio.play("startup");

    InputManager input;
    input.init();
    input.swapAB = cfg.swapAB;

    ThemeColors theme = ThemeColors::fromConfig(cfg.darkMode, cfg.accentIdx, cfg.bgStyleIdx, cfg.glassTransparency);
    TextureCache texCache;

    HomeView home;
    home.initAnims();
    home.iconSizeMode = cfg.iconSize;
    SettingsView settings;
    ScraperWorker scraperWorker;
    FileBrowserView filesView;
    MusicPlayerView musicView;
    ShopView shopView;
    LockAndProfileView lockView;
    KeyboardModal keyboard;

    std::vector<AppItem> allItems;
    std::vector<AppItem> drawerItems;
    std::vector<AppItem> libraryItems;
    int libraryCacheFilter = -1;
    size_t libraryCacheSize = 0;
    auto refreshLibraryItems = [&]() {
                if (libraryCacheFilter == home.drawerFilter && libraryCacheSize == drawerItems.size()) return;
                libraryCacheFilter = home.drawerFilter; libraryCacheSize = drawerItems.size();
                libraryItems.clear();
                for (const auto& item : drawerItems) {
                    const bool emu = item.kind == ItemKind::EmulatorSystem;
                    const bool port = item.kind == ItemKind::PortGame;
                    const bool rom = item.kind == ItemKind::RomGame;
                    if (home.drawerFilter == 0 || (home.drawerFilter == 1 && emu) ||
                        (home.drawerFilter == 2 && port) || (home.drawerFilter == 3 && (rom || port)))
                        libraryItems.push_back(item);
                }
    };

    std::vector<AppItem> currentRoms;
    std::vector<AppItem> currentFolderItems;
    std::string currentEmuTitle;
    std::string currentEmuBackground;
    std::string currentEmuIcon;
    std::string currentFolderTitle;
    int activeFolderIdx = -1;
    int pickerCursor = 0;
    int appsDrawerIdx = 0;
    PopupTransition subPopup;
    bool subPopupIsDrawer = false;

    // Nintendo Switch-style Suspend/Resume state
    int suspendedPid = -1;
    std::string suspendedId;
    std::string suspendedTitle;
    std::string suspendedFramePath;
    SDL_Texture* suspendedFrameTex = nullptr;
    SDL_Texture* transitionBlurTexture = nullptr;
    auto restoreDisplayAfterExternalApp = [&]() {
        // Some KMSDRM ports leave SDL's display/renderer state unusable after
        // exiting. Recreate the video device after the child session is gone.
        TextTextureCache::clear();
        texCache.clear();
        if (suspendedFrameTex) {
            SDL_DestroyTexture(suspendedFrameTex);
            suspendedFrameTex = nullptr;
        }
        if (transitionBlurTexture) {
            SDL_DestroyTexture(transitionBlurTexture);
            transitionBlurTexture = nullptr;
        }
        if (renderer) { SDL_DestroyRenderer(renderer); renderer = nullptr; }
        if (window) { SDL_DestroyWindow(window); window = nullptr; }
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        if (SDL_InitSubSystem(SDL_INIT_VIDEO) < 0) {
            SDL_LogError(SDL_LOG_CATEGORY_VIDEO, "Video reinitialization failed: %s", SDL_GetError());
            return false;
        }
        createWindowAndRenderer();
        if (!window || !renderer) return false;
        SDL_ShowWindow(window);
        SDL_RaiseWindow(window);
        return true;
    };
    AppItem suspendedItem;
    bool suspendedIsRom = false;
    AppItem queuedLaunchItem;
    bool queuedIsRom = false;
    ScreenState queuedReturnState = ScreenState::Home;

    auto clearSuspendedState = [&]() {
        if (suspendedFrameTex) {
            SDL_DestroyTexture(suspendedFrameTex);
            suspendedFrameTex = nullptr;
        }
        if (!suspendedFramePath.empty()) {
            std::error_code ec;
            fs::remove(suspendedFramePath, ec);
            suspendedFramePath.clear();
        }
        suspendedPid = -1;
        suspendedId.clear();
        suspendedTitle.clear();
        suspendedItem = AppItem{};
        suspendedIsRom = false;
    };

    auto rebuildItems = [&]() {
        libraryCacheFilter = -1;
        allItems.clear();
        drawerItems.clear();
        auto addUtility = [&](const std::string& id, const std::string& title, const std::string& icon, ItemKind kind) {
            AppItem item;
            item.id = id;
            item.title = title;
            item.subtitle = "Madora";
            item.iconPath = assetsRoot + "/icons/" + icon;
            item.kind = kind;
            drawerItems.push_back(item);
        };
        addUtility("drawer_home", "Inicio", "glyph_home.png", ItemKind::SystemApp);
        AppItem portMaster;
        portMaster.id = "drawer_portmaster";
        portMaster.title = "PortMaster";
        portMaster.subtitle = "Ports";
        portMaster.iconPath = assetsRoot + "/icons/glyph_ports.png";
        portMaster.launchCmd = findPortMasterScript();
        portMaster.kind = ItemKind::PortsHub;
        drawerItems.push_back(portMaster);
        addUtility("drawer_shop", "Madora Shop", "madora_shop.png", ItemKind::SystemApp);
        addUtility("drawer_online", "Madora Online", "madora_online.png", ItemKind::SystemApp);
        addUtility("drawer_music", "Multimedia", "glyph_media.png", ItemKind::SystemApp);
        addUtility("drawer_files", "Archivos", "glyph_files.png", ItemKind::SystemApp);
        addUtility("drawer_settings", "Ajustes", "glyph_settings.png", ItemKind::SystemApp);

        for (size_t fi = 0; fi < cfg.folders.size(); ++fi) {
            AppItem folder{"folder_" + std::to_string(fi), cfg.folders[fi].name, "Folder", assetsRoot + "/icons/glyph_files.png", "", "", "", "", "", ItemKind::UserFolder, 1, 1, true};
            allItems.push_back(folder);
            drawerItems.push_back(folder);
        }

        for (auto& p : PortManager::scanPorts(cfg.portsDirectory, assetsRoot)) {
            if (p.id != "portmaster_client") {
                allItems.push_back(p);
                drawerItems.push_back(p);
            }
        }
        for (auto& tool : PortManager::scanTools()) {
            std::string title = tool.title;
            std::transform(title.begin(), title.end(), title.begin(), ::tolower);
            if (title != "portmaster") {
                // dArkOS maintenance scripts belong in Ajustes > Herramientas,
                // not mixed into the user's game/application grid.
                drawerItems.push_back(tool);
            }
        }

        auto emus = EmulatorManager::scanInstalledEmulators(cfg.romsRoot, assetsRoot);
        for (auto& emu : emus) {
            allItems.push_back(emu);
            drawerItems.push_back(emu);
            auto roms = EmulatorManager::scanSystemRoms(cfg.romsRoot, emu.systemId, assetsRoot, cfg.preferences);
            for (auto& r : roms) {
                drawerItems.push_back(r);
                if (std::find(cfg.pinnedIds.begin(), cfg.pinnedIds.end(), r.id) != cfg.pinnedIds.end()) {
                    r.kind = ItemKind::PortGame;
                    allItems.push_back(r);
                }
            }
        }
        for (auto& w : PortManager::scanCustomWidgets(cfg.widgetsDirectory)) {
            allItems.push_back(w);
            drawerItems.push_back(w);
        }

        auto applyCustomIcons = [&](std::vector<AppItem>& items) {
            for (auto& item : items) {
                std::string safeId = item.id;
                for (char& c : safeId) if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-')) c = '_';
                for (const auto& ext : {".png", ".jpg", ".jpeg"}) {
                    const std::string path = cfg.romsRoot + "/madora/icons/" + safeId + ext;
                    if (fs::exists(path)) { item.iconPath = path; item.coverPath = path; break; }
                }
                for (const auto& ext : {".png", ".jpg", ".jpeg"}) {
                    const std::string path = cfg.romsRoot + "/madora/backgrounds/" + safeId + ext;
                    if (fs::exists(path)) { item.bgPath = path; break; }
                }
            }
        };
        applyCustomIcons(allItems);
        applyCustomIcons(drawerItems);

        // The companion reads this lightweight index from EASYROMS.
        {
            std::error_code ec;
            fs::create_directories(cfg.romsRoot + "/madora", ec);
            std::ofstream index(cfg.romsRoot + "/madora/library-index.tsv.tmp");
            auto clean = [](std::string s) {
                for (char& c : s) if (c == '\t' || c == '\n' || c == '\r') c = ' ';
                return s;
            };
            for (const auto& item : drawerItems)
                if (item.kind == ItemKind::RomGame || item.kind == ItemKind::PortGame)
                    index << clean(item.id) << '\t' << clean(item.title) << '\t' << clean(item.subtitle) << '\n';
            index.close();
            if (index) fs::rename(cfg.romsRoot + "/madora/library-index.tsv.tmp", cfg.romsRoot + "/madora/library-index.tsv", ec);
        }

        if (!cfg.homeOrder.empty()) {
            std::unordered_map<std::string, int> rank;
            for (int i = 0; i < (int)cfg.homeOrder.size(); ++i) rank[cfg.homeOrder[i]] = i;
            std::stable_sort(allItems.begin(), allItems.end(), [&](const AppItem& a, const AppItem& b) {
                if (a.id == "apps_drawer") return true;
                if (b.id == "apps_drawer") return false;
                int ra = rank.count(a.id) ? rank[a.id] : 9999;
                int rb = rank.count(b.id) ? rank[b.id] : 9999;
                return ra < rb;
            });
        }
    };
    rebuildItems();

    bool running = true;
    bool restartRequested = false;
    bool factoryResetRequested = false;
    ScreenState state = ScreenState::BootIntro;
    float bootTimer = 0.0f;
    float tintFadeAlpha = 0.0f;
    float lockFnTapWindow = 0.0f;
    float unlockFade = 0.0f;
    float powerFadeAlpha = 0.0f;
    float wakeFadeAlpha = 0.0f;
    float hudTimer = 0.0f;
    float hudVisibility = 0.0f;
    bool gameScreenOff = false;
    std::string hudLabel;
    bool hudIsVolume = false;
    AnimValue hudFill;
    hudFill.snap(0.8f);
    hudFill.speed = 16.0f;
    float toastTimer = 0.0f;
    float inactivitySeconds = 0.0f;
    std::string toastMsg;
    bool notificationsOpen = false;
    bool controlCenterOpen = false;
    float bottomSheetProgress = 0.0f;
    float bottomSheetVelocity = 0.0f;
    float notificationCarouselOffset = 0.0f;
    float notificationCarouselVelocity = 0.0f;
    float lockUnlockHoldProgress = 0.0f;
    bool lockUnlockHoldFired = false;
    int controlCenterFocus = 0;
    int selectedNotification = 0;
    int updateCheckStatus = 0; // 0 idle, 1 checking, 2 current, 3 available, 4 offline, 5 error
    int updateCheckPid = -1;
    std::string updateCheckVersion;
    std::string updateCheckMessage;
    float updateCheckElapsed = 0.0f;
    bool updateCheckManual = false;
    std::string updateCheckStatePath = cfg.romsRoot + "/madora/update-check.txt";
    std::string notificationLogPath = cfg.romsRoot + "/madora/notifications.log";
    std::string lastUpdateAlertPath = cfg.romsRoot + "/madora/last-update-alert.txt";
    std::vector<std::string> notifications;
    std::string portCheckStatePath = cfg.romsRoot + "/madora/portmaster-check.txt";
    std::string lastPortMasterAlertPath = cfg.romsRoot + "/madora/last-portmaster-alert.txt";
    std::string portMasterStatusText = "Comprobando PortMaster en segundo plano";
    int portCheckPid = -1;
    float portCheckElapsed = 0.0f;
    bool portCheckManual = false;
    std::string pendingLaunchCmd;
    std::string pendingLaunchId;
    std::string pendingLaunchTitle;
    bool pendingIsRom = false;
    ScreenState returnTargetState = ScreenState::Home;
    AppItem transitionItem;
    float transitionFromX = 320.0f, transitionFromY = 218.0f;
    std::string targetIconId;
    bool customizePickerOpen = false;
    int customizePickerChoice = 0;
    std::string customizeItemTitle;
    ScreenState avatarReturnState = ScreenState::Home;

    auto showToast = [&](const std::string& msg) {
        toastMsg = msg;
        toastTimer = 1.8f;
    };

    auto addNotification = [&](const std::string& message, bool alert = false) {
        if (message.empty()) return;
        notifications.insert(notifications.begin(), message);
        if (notifications.size() > 12) notifications.resize(12);
        std::error_code ec;
        fs::create_directories(fs::path(notificationLogPath).parent_path(), ec);
        std::ofstream log(notificationLogPath, std::ios::app);
        if (log.is_open()) log << static_cast<long long>(std::time(nullptr)) << '\t' << message << '\n';
        if (alert) showToast(message);
    };

    {
        std::ifstream log(notificationLogPath);
        std::string line;
        while (std::getline(log, line)) {
            const auto separator = line.find('\t');
            if (separator != std::string::npos && separator + 1 < line.size()) notifications.push_back(line.substr(separator + 1));
        }
        std::reverse(notifications.begin(), notifications.end());
        if (notifications.size() > 12) notifications.resize(12);
        if (notifications.empty()) notifications.push_back("Madora 1.0 AERO RAY está lista");
    }

    auto persistNow = [&]() {
        saveConfig(cfg, audio.currentTrackIdx, cfgPath);
    };

    auto startUpdateCheck = [&](bool manual = false) {
        if (updateCheckStatus == 1) return;
        const std::string checker = assetsRoot + "/check_updates.sh";
        if (!fs::is_regular_file(checker)) {
            updateCheckStatus = 5;
            updateCheckMessage = "Falta el verificador de actualizaciones";
            if (manual) showToast(updateCheckMessage);
            return;
        }
        std::error_code ec;
        fs::remove(updateCheckStatePath, ec);
        updateCheckVersion.clear();
        updateCheckMessage.clear();
        updateCheckElapsed = 0.0f;
        updateCheckManual = manual;
        updateCheckStatus = 1;
        if (manual) showToast("Buscando actualizaciones de Madora");
#ifdef __linux__
        updateCheckPid = fork();
        if (updateCheckPid == 0) {
            execl("/bin/bash", "bash", checker.c_str(), cfg.romsRoot.c_str(), static_cast<char*>(nullptr));
            _exit(127);
        }
        if (updateCheckPid < 0) {
            updateCheckStatus = 5;
            updateCheckMessage = "No se pudo iniciar la búsqueda";
            if (manual) showToast(updateCheckMessage);
        }
#else
        updateCheckStatus = 4;
        updateCheckMessage = "El buscador de actualizaciones solo está disponible en la consola Madora.";
        if (manual) showToast(updateCheckMessage);
#endif
    };

    auto refreshUpdateCheck = [&]() {
#ifdef __linux__
        if (updateCheckPid <= 0) return;
        int childStatus = 0;
        const pid_t done = waitpid(updateCheckPid, &childStatus, WNOHANG);
        if (done == 0) {
            updateCheckElapsed += 1.0f / 60.0f;
            if (updateCheckElapsed > 40.0f) {
                kill(updateCheckPid, SIGTERM);
                waitpid(updateCheckPid, nullptr, 0);
                updateCheckPid = -1;
                updateCheckStatus = 5;
                updateCheckMessage = "GitHub tardó demasiado en responder. Comprueba Wi-Fi e inténtalo otra vez.";
                if (updateCheckManual) addNotification(updateCheckMessage, true);
                updateCheckManual = false;
            }
            return;
        }
        updateCheckPid = -1;
        std::ifstream result(updateCheckStatePath);
        std::string resultName;
        std::getline(result, resultName);
        std::getline(result, updateCheckVersion);
        std::getline(result, updateCheckMessage);
        if (resultName == "available") {
            updateCheckStatus = 3;
            updateCheckMessage = "Hay una actualización disponible: " + updateCheckVersion;
            std::string lastAlert;
            std::ifstream previousAlert(lastUpdateAlertPath);
            std::getline(previousAlert, lastAlert);
            if (lastAlert != updateCheckVersion) {
                addNotification("Actualización inminente · Madora " + updateCheckVersion, true);
                std::ofstream savedAlert(lastUpdateAlertPath, std::ios::trunc);
                if (savedAlert.is_open()) savedAlert << updateCheckVersion << '\n';
            } else if (updateCheckManual) {
                showToast("Actualización " + updateCheckVersion + " disponible; pulsa Y para instalar");
            }
        } else if (resultName == "current") {
            updateCheckStatus = 2;
            updateCheckMessage = "Madora ya está actualizada (" + updateCheckVersion + ").";
            if (updateCheckManual) showToast(updateCheckMessage);
        } else if (resultName == "offline") {
            updateCheckStatus = 4;
            if (updateCheckMessage.empty()) updateCheckMessage = "No se pudo conectar con GitHub. Comprueba Wi-Fi.";
            if (updateCheckManual) addNotification(updateCheckMessage, true);
        } else {
            updateCheckStatus = 5;
            if (updateCheckMessage.empty()) updateCheckMessage = "No se pudo leer el resultado de GitHub.";
            if (updateCheckManual) addNotification(updateCheckMessage, true);
        }
        updateCheckManual = false;
#endif
    };

    auto startPortCheck = [&](bool manual = false) {
        if (portCheckPid > 0) {
            if (manual) showToast("PortMaster ya se está comprobando en segundo plano");
            return;
        }
        const std::string checker = assetsRoot + "/check_portmaster_updates.py";
        if (!fs::is_regular_file(checker)) {
            portMasterStatusText = "Falta el verificador de PortMaster";
            settings.setPortMasterStatus(portMasterStatusText);
            if (manual) showToast(portMasterStatusText);
            return;
        }
        portCheckManual = manual;
        portCheckElapsed = 0.0f;
        portMasterStatusText = manual ? "Buscando novedades en PortMaster…" : "Comprobando PortMaster en segundo plano…";
        settings.setPortMasterStatus(portMasterStatusText);
#ifdef __linux__
        portCheckPid = fork();
        if (portCheckPid == 0) {
            if (manual) execlp("python3", "python3", checker.c_str(), cfg.romsRoot.c_str(), "--force", static_cast<char*>(nullptr));
            else execlp("python3", "python3", checker.c_str(), cfg.romsRoot.c_str(), static_cast<char*>(nullptr));
            _exit(127);
        }
        if (portCheckPid < 0) {
            portCheckPid = -1;
            portMasterStatusText = "No se pudo iniciar la comprobación de PortMaster";
            settings.setPortMasterStatus(portMasterStatusText);
            if (manual) showToast(portMasterStatusText);
        }
#else
        portMasterStatusText = "La comprobación de PortMaster se ejecuta en la consola";
        settings.setPortMasterStatus(portMasterStatusText);
#endif
    };

    auto refreshPortCheck = [&]() {
#ifdef __linux__
        if (portCheckPid <= 0) return;
        int childStatus = 0;
        const pid_t done = waitpid(portCheckPid, &childStatus, WNOHANG);
        if (done == 0) {
            portCheckElapsed += 1.0f / 60.0f;
            if (portCheckElapsed > 120.0f) {
                kill(portCheckPid, SIGTERM);
                waitpid(portCheckPid, nullptr, 0);
                portCheckPid = -1;
                portMasterStatusText = "PortMaster tardó demasiado. Vuelve a intentarlo desde Ajustes.";
                settings.setPortMasterStatus(portMasterStatusText);
                if (portCheckManual) addNotification(portMasterStatusText, true);
                portCheckManual = false;
            }
            return;
        }
        portCheckPid = -1;
        std::ifstream result(portCheckStatePath);
        std::string resultName, message, eventId;
        std::getline(result, resultName);
        std::getline(result, message);
        std::getline(result, eventId);
        if (message.empty()) message = "No se pudo leer el resultado de PortMaster.";
        portMasterStatusText = message;
        settings.setPortMasterStatus(message);
        if (resultName == "ok" && !eventId.empty()) {
            std::string lastAlert;
            std::ifstream previousAlert(lastPortMasterAlertPath);
            std::getline(previousAlert, lastAlert);
            if (eventId != lastAlert) {
                addNotification(message, true);
                std::ofstream savedAlert(lastPortMasterAlertPath, std::ios::trunc);
                if (savedAlert.is_open()) savedAlert << eventId << '\n';
            } else if (portCheckManual) {
                showToast("PortMaster ya revisó estas novedades");
            }
        } else if (portCheckManual) {
            if (resultName == "ok") showToast(message);
            else addNotification(message, true);
        }
        portCheckManual = false;
#endif
    };

    std::vector<AppItem> lockRecommendations;
    auto rebuildLockRecommendations = [&]() {
        lockRecommendations.clear();
        auto addCandidate = [&](const std::string& id) {
            for (const auto& item : drawerItems) {
                if (item.id == id && !item.launchCmd.empty() && item.kind != ItemKind::EmulatorSystem &&
                    std::none_of(lockRecommendations.begin(), lockRecommendations.end(), [&](const AppItem& e) { return e.id == id; })) {
                    lockRecommendations.push_back(item);
                    return;
                }
            }
        };
        if (!suspendedId.empty()) addCandidate(suspendedId);
        for (const auto& id : cfg.recentIds) if (lockRecommendations.size() < 4) addCandidate(id);
        if (lockRecommendations.size() < 4 && !drawerItems.empty()) {
            const size_t offset = static_cast<size_t>((std::time(nullptr) / 86400) % std::max<size_t>(1, drawerItems.size()));
            for (size_t n = 0; n < drawerItems.size() && lockRecommendations.size() < 4; ++n)
                addCandidate(drawerItems[(offset + n) % drawerItems.size()].id);
        }
        lockView.lockRecommendationIdx = lockRecommendations.empty() ? 0 :
            std::min(lockView.lockRecommendationIdx, static_cast<int>(lockRecommendations.size()) - 1);
    };

    auto enterLockscreen = [&]() {
        rebuildLockRecommendations();
        lockView.lockContinueSelected = (suspendedPid > 0);
        lockView.lockRecommendationIdx = 0;
        lockView.pinInput.clear();
        lockView.pinHelpVisible = false;
        lockView.pinSelectedKey = 0;
        lockView.anim.open();
        subPopup.active = false;
        subPopup.closing = false;
        state = ScreenState::Lockscreen;
    };

    auto restoreUiAfterSystemResume = [&](bool suppressWakePower) {
        // KMS/DRM can return from system sleep with a stale SDL backbuffer.
        // Recreate the window and renderer before drawing the lockscreen.
        bool displayReady = restoreDisplayAfterExternalApp();
        if (!displayReady) {
            SDL_Delay(120);
            displayReady = restoreDisplayAfterExternalApp();
        }
        SystemBackend::setBrightness(cfg.brightness);
        SystemBackend::setPowerSaver(cfg.powerSaver);
        input.shutdown();
        input.init();
        input.swapAB = cfg.swapAB;
        if (suppressWakePower) input.suppressPowerKeyFor(1200);
        SDL_FlushEvents(SDL_FIRSTEVENT, SDL_LASTEVENT);
        audio.resumeBgm();
        return displayReady;
    };

    auto prepareAppTransition = [&](const AppItem& item) {
        if (transitionBlurTexture) {
            SDL_DestroyTexture(transitionBlurTexture);
            transitionBlurTexture = nullptr;
        }
        transitionItem = item;
        const int size = (home.iconSizeMode == 0) ? 112 : (home.iconSizeMode == 2 ? 160 : 136);
        transitionFromX = 320.0f;
        transitionFromY = 218.0f;
        if (state == ScreenState::AppsDrawer) {
            transitionFromX = 42.0f;
            transitionFromY = static_cast<float>(129 + appsDrawerIdx * 50 - home.drawerScrollY.current);
        } else if (state == ScreenState::Home || state == ScreenState::EmulatorGames || state == ScreenState::FolderGames) {
            // The shared carousel keeps the focused cover at the same anchor.
            transitionFromX = motion::ActiveX + motion::ActiveWidth / 2.0f;
            transitionFromY = motion::CarouselY + motion::ActiveHeight / 2.0f;
        } else {
            const auto visible = home.filteredItems(allItems, cfg.pinnedIds, cfg.recentIds);
            auto it = std::find_if(visible.begin(), visible.end(), [&](const AppItem& candidate) { return candidate.id == item.id; });
            if (it != visible.end()) {
                const int idx = static_cast<int>(it - visible.begin());
                transitionFromX = static_cast<float>(16 + idx * (size + 16) - home.scrollX.current + size / 2);
            } else if ((state == ScreenState::EmulatorGames || state == ScreenState::FolderGames) && home.selectedIdx >= 0) {
                transitionFromX = static_cast<float>(16 + home.selectedIdx * (size + 16) - home.scrollX.current + size / 2);
            }
            transitionFromY = 150.0f + size / 2.0f;
        }
    };

    auto animateHomeReturn = [&](const AppItem& anchor) {
        if (transitionBlurTexture) {
            SDL_DestroyTexture(transitionBlurTexture);
            transitionBlurTexture = nullptr;
        }
        transitionItem = anchor;
        transitionFromX = 320.0f;
        transitionFromY = 218.0f;
        tintFadeAlpha = 1.0f;
        returnTargetState = ScreenState::Home;
        subPopup.close();
        const auto visible = home.filteredItems(allItems, cfg.pinnedIds, cfg.recentIds);
        auto selectedHome = std::find_if(visible.begin(), visible.end(), [&](const AppItem& item) { return item.id == anchor.id; });
        home.selectedIdx = selectedHome == visible.end() ? 0 : static_cast<int>(selectedHome - visible.begin());
        home.scrollX.snap(0.0f);
        home.ensureVisible(home.selectedIdx, static_cast<int>(visible.size()));
        state = ScreenState::ReturningFadeIn;
    };

    auto closeSystemCarousel = [&]() {
        AppItem anchor;
        const ItemKind kind = state == ScreenState::EmulatorGames ? ItemKind::EmulatorSystem : ItemKind::UserFolder;
        const std::string& title = state == ScreenState::EmulatorGames ? currentEmuTitle : currentFolderTitle;
        auto found = std::find_if(allItems.begin(), allItems.end(), [&](const AppItem& item) {
            return item.kind == kind && item.title == title;
        });
        if (found != allItems.end()) anchor = *found;
        else {
            anchor.id = "carousel_exit";
            anchor.title = title;
            anchor.iconPath = assetsRoot + "/icons/glyph_emulators.png";
        }
        animateHomeReturn(anchor);
    };

    auto switchToProfile = [&](const std::string& uname) {
        cfg = MadoraConfig{};
        cfg.activeUser = uname;
        if (fs::exists("/roms2") && !fs::exists("/roms/ports")) {
            cfg.romsRoot = "/roms2";
            cfg.portsDirectory = "/roms2/ports";
            cfg.widgetsDirectory = "/roms2/madora/widgets";
        }
        cfgPath = usersDir + "/" + uname + ".cfg";
        int trk = 0;
        loadConfig(cfg, trk, cfgPath);
        audio.currentTrackIdx = trk;
        audio.setMasterVolume(cfg.systemVolume);
        audio.setBgmEnabled(cfg.bgmEnabled);
        audio.setSfxEnabled(cfg.uiSoundsEnabled);
        SystemBackend::setBrightness(cfg.brightness);
        SystemBackend::setPowerSaver(cfg.powerSaver);
        input.swapAB = cfg.swapAB;
        home.iconSizeMode = cfg.iconSize;
        theme = ThemeColors::fromConfig(cfg.darkMode, cfg.accentIdx, cfg.bgStyleIdx, cfg.glassTransparency);
        userAvatarPaths = scanUserAvatars(usersDir, scanUsers(usersDir));
        rebuildItems();
        home.selectedIdx = 0;
        home.dockIdx = -1;
        home.profileFocus = 0;
        home.scrollX.snap(0.0f);
        settings.buildCategories(cfg, audio, cfg.romsRoot);
        persistNow();
    };

    auto animateProfileHome = [&](const std::string& uname) {
        transitionItem = AppItem{};
        transitionItem.title = uname;
        auto avatar = userAvatarPaths.find(uname);
        transitionItem.iconPath = avatar != userAvatarPaths.end() ? avatar->second : assetsRoot + "/icons/icon_profile.png";
        transitionItem.coverPath.clear();
        int circleSize = usersList.size() + (usersList.size() < LockAndProfileView::MAX_USERS ? 1 : 0) <= 4 ? 112 : 96;
        int columns = std::min(5, static_cast<int>(usersList.size()) + (usersList.size() < LockAndProfileView::MAX_USERS ? 1 : 0));
        columns = std::max(1, columns);
        int rows = (static_cast<int>(usersList.size()) + (usersList.size() < LockAndProfileView::MAX_USERS ? 1 : 0) + columns - 1) / columns;
        int row = lockView.selectedProfile / columns;
        int col = lockView.selectedProfile % columns;
        int rowCount = (row == rows - 1)
            ? static_cast<int>(usersList.size()) + (usersList.size() < LockAndProfileView::MAX_USERS ? 1 : 0) - row * columns
            : columns;
        int gapX = circleSize == 112 ? 28 : 16;
        int rowWidth = rowCount * circleSize + std::max(0, rowCount - 1) * gapX;
        transitionFromX = static_cast<float>((640 - rowWidth) / 2 + col * (circleSize + gapX) + circleSize / 2);
        transitionFromY = static_cast<float>(((rows == 1) ? 180 : 142) + row * 28 + circleSize / 2);
        tintFadeAlpha = 1.0f;
        returnTargetState = ScreenState::Home;
        state = ScreenState::ReturningFadeIn;
    };

    auto resetUiToDefaults = [&]() {
        const std::string activeUser = cfg.activeUser;
        const std::string avatarPath = cfg.avatarPath;
        const std::string romsRoot = cfg.romsRoot;
        const std::string portsDirectory = cfg.portsDirectory;
        const std::string widgetsDirectory = cfg.widgetsDirectory;
        const bool wifiEnabled = cfg.wifiEnabled;
        const std::string savedSsid = cfg.savedSsid;
        cfg = MadoraConfig{};
        cfg.activeUser = activeUser;
        cfg.avatarPath = avatarPath;
        cfg.romsRoot = romsRoot;
        cfg.portsDirectory = portsDirectory;
        cfg.widgetsDirectory = widgetsDirectory;
        cfg.wifiEnabled = wifiEnabled;
        cfg.savedSsid = savedSsid;
        audio.currentTrackIdx = 0;
        audio.setMasterVolume(cfg.systemVolume);
        audio.setBgmEnabled(cfg.bgmEnabled);
        audio.setSfxEnabled(cfg.uiSoundsEnabled);
        SystemBackend::setSystemVolume(cfg.systemVolume);
        SystemBackend::setBrightness(cfg.brightness);
        SystemBackend::setPowerSaver(cfg.powerSaver);
        input.swapAB = cfg.swapAB;
        home.iconSizeMode = cfg.iconSize;
        theme = ThemeColors::fromConfig(cfg.darkMode, cfg.accentIdx, cfg.bgStyleIdx, cfg.glassTransparency);
        rebuildItems();
        settings.buildCategories(cfg, audio, cfg.romsRoot);
        settings.anim.close();
        state = ScreenState::Home;
        persistNow();
        showToast("Interfaz restablecida");
    };

    auto recordRecent = [&](const std::string& itemId) {
        if (itemId.empty()) return;
        {
            const std::string path = cfg.romsRoot + "/madora/play-stats.tsv";
            std::unordered_map<std::string, int> counts;
            std::ifstream in(path);
            std::string line;
            while (std::getline(in, line)) {
                const auto sep = line.find('\t');
                if (sep != std::string::npos) {
                    try { counts[line.substr(0, sep)] = std::stoi(line.substr(sep + 1)); } catch (...) {}
                }
            }
            ++counts[itemId];
            std::ofstream out(path + ".tmp");
            for (const auto& entry : counts) out << entry.first << '\t' << entry.second << '\n';
            out.close();
            std::error_code ec;
            if (out) fs::rename(path + ".tmp", path, ec);
        }
        cfg.recentIds.erase(std::remove(cfg.recentIds.begin(), cfg.recentIds.end(), itemId), cfg.recentIds.end());
        cfg.recentIds.insert(cfg.recentIds.begin(), itemId);
        if (cfg.recentIds.size() > 16) cfg.recentIds.resize(16);
        persistNow();
    };

    auto resumeSuspendedGame = [&]() {
#ifdef __linux__
        if (suspendedPid <= 0 || !SessionManager::isSessionAlive(suspendedPid)) {
            SessionManager::logEvent(cfg.romsRoot, "RESUME_GONE", "Suspended session ended before resume; returning to Home title=\"" + suspendedTitle + "\"");
            clearSuspendedState();
            showToast("El juego se cerró y ya no se puede reanudar");
            state = ScreenState::Home;
            return;
        }
        audio.play("select");
        tintFadeAlpha = 0.0f;
        state = ScreenState::ResumingFadeOut;
#else
        audio.play("select");
        state = ScreenState::Home;
#endif
    };

    auto requestGameLaunch = [&](const AppItem& item, bool isRom, ScreenState retState) {
        AppItem launchItem = item;
        if (item.kind == ItemKind::RomGame || item.kind == ItemKind::PortGame) {
            std::ifstream policy(cfg.romsRoot + "/madora/parental-blocked.txt");
            std::string blocked;
            while (std::getline(policy, blocked)) {
                if (blocked == item.id) {
                    showToast("Juego bloqueado por el control parental");
                    audio.play("error");
                    return;
                }
            }
        }
        // Resuming does not require rediscovering the ROM or its launcher.
        // A removable drive or changed core must not block an existing session.
        if (suspendedPid > 0 && !item.id.empty() && item.id == suspendedId) {
            resumeSuspendedGame();
            return;
        }
        // ROM rows may have been cached before the user changed the selected
        // emulator. Resolve the command from the current saved setting at the
        // last possible moment, so every launch uses the choice shown in Settings.
        if (isRom && !item.systemId.empty()) {
            const auto freshRoms = EmulatorManager::scanSystemRoms(cfg.romsRoot, item.systemId, assetsRoot, cfg.preferences);
            const auto fresh = std::find_if(freshRoms.begin(), freshRoms.end(), [&](const AppItem& rom) {
                return rom.id == item.id;
            });
            if (fresh == freshRoms.end() || fresh->launchCmd.empty()) {
                showToast("No se pudo preparar el emulador seleccionado para este juego");
                audio.play("error");
                return;
            }
            launchItem.launchCmd = fresh->launchCmd;
            launchItem.subtitle = fresh->subtitle;
        }
#ifdef __linux__
        if (suspendedPid > 0) {
            if (SessionManager::isSessionAlive(suspendedPid)) {
                if (!launchItem.id.empty() && launchItem.id == suspendedId) {
                    resumeSuspendedGame();
                    return;
                }
                queuedLaunchItem = launchItem;
                queuedIsRom = isRom;
                queuedReturnState = retState;
                lockView.suspendBtnIdx = 0;
                audio.play("open");
                state = ScreenState::SuspendPrompt;
                return;
            }
            SessionManager::logEvent(cfg.romsRoot, "EXIT_SELF", "Cleared dead suspended session=" + std::to_string(suspendedPid));
            clearSuspendedState();
        }
#endif
        prepareAppTransition(launchItem);
        audio.play("open");
        recordRecent(launchItem.id);
        suspendedItem = launchItem;
        suspendedIsRom = isRom;
        pendingLaunchId = launchItem.id;
        pendingLaunchTitle = launchItem.title;
        pendingLaunchCmd = launchItem.launchCmd;
        pendingIsRom = isRom;
        returnTargetState = retState;
        tintFadeAlpha = 0.0f;
        state = ScreenState::LaunchingFadeOut;
    };

    auto openMusicPlayer = [&]() {
        musicView.open(audio, cfg.romsRoot);
        state = ScreenState::MusicPlayer;
    };
    musicView.onLaunchVideo = [&](const std::string& path) {
        const int hasPlayer = std::system("command -v mpv >/dev/null 2>&1 || command -v ffplay >/dev/null 2>&1");
        if (hasPlayer != 0) { showToast("Instala mpv o ffplay para reproducir vídeos"); return; }
        AppItem video;
        video.id = "media_video";
        video.title = fs::path(path).stem().string();
        video.launchCmd = "if command -v mpv >/dev/null 2>&1; then exec mpv --fullscreen --really-quiet " + EmulatorManager::shellQuote(path) +
                          "; else exec ffplay -fs -autoexit -loglevel error " + EmulatorManager::shellQuote(path) + "; fi";
        requestGameLaunch(video, true, ScreenState::Home);
        musicView.anim.close();
    };

    auto persistOrder = [&]() {
        cfg.homeOrder.clear();
        for (const auto& it : allItems) cfg.homeOrder.push_back(it.id);
        persistNow();
    };

    int companionPid = -1;
    int hostPid = -1;
    int hostMode = 1;
    for (const auto& pref : cfg.preferences) if (pref.rfind("host_mode=", 0) == 0) {
        try { hostMode = std::max(0, std::min(2, std::stoi(pref.substr(10)))); } catch (...) {}
    }
    settings.onHostModeChanged = [&](int value) {
        hostMode = std::max(0, std::min(2, value));
        showToast(hostPid > 0 ? "Calidad guardada · reinicia Host para aplicarla" : "Calidad de Host guardada");
    };
    settings.onHostStart = [&]() {
#ifdef __linux__
        if (hostPid > 0 && waitpid(hostPid, nullptr, WNOHANG) == hostPid) hostPid = -1;
        if (hostPid <= 0) {
            const std::string script = assetsRoot + "/madora-host.py";
            if (!fs::is_regular_file(script)) { showToast("Falta Madora Host"); return; }
            hostPid = fork();
            if (hostPid == 0) {
                const char* fps[] = {"15", "20", "30"};
                const char* quality[] = {"8", "7", "5"};
                execlp("python3", "python3", script.c_str(), "--fps", fps[hostMode],
                       "--quality", quality[hostMode], static_cast<char*>(nullptr));
                _exit(127);
            }
        }
        if (hostPid > 0) {
            settings.hostInfo = "http://" + SystemBackend::getIpAddress() + ":8766";
            for (auto& cat : settings.categories) for (auto& opt : cat.options)
                if (opt.id == "host_start") opt.infoText = settings.hostInfo;
            showToast("Host Alpha 2.0: " + settings.hostInfo + " · " + std::to_string(hostMode == 0 ? 15 : hostMode == 1 ? 20 : 30) + " FPS");
        } else showToast("No se pudo iniciar Host");
#else
        showToast("Host disponible en Linux");
#endif
    };
    settings.onHostStop = [&]() {
#ifdef __linux__
        if (hostPid > 0) { kill(hostPid, SIGTERM); waitpid(hostPid, nullptr, 0); hostPid = -1; }
#endif
        settings.hostInfo = "Inactivo";
        for (auto& cat : settings.categories) for (auto& opt : cat.options)
            if (opt.id == "host_start") opt.infoText = settings.hostInfo;
        showToast("Madora Host detenido");
    };
    auto companionStatus = [&](const std::string& message) {
        settings.companionInfo = message;
        for (auto& category : settings.categories) for (auto& option : category.options)
            if (option.id == "mymadora") option.infoText = message;
    };
    settings.onCompanion = [&]() {
#ifdef __linux__
        if (companionPid > 0 && waitpid(companionPid, nullptr, WNOHANG) == companionPid) companionPid = -1;
        if (companionPid <= 0) {
            const std::string script = assetsRoot + "/myMadora-companion.py";
            if (!fs::is_regular_file(script)) { showToast("Falta el componente myMadora"); return; }
            std::error_code ec;
            fs::remove(cfg.romsRoot + "/madora/companion-session.txt", ec);
            companionPid = fork();
            if (companionPid == 0) {
                execlp("python3", "python3", script.c_str(), "--root", cfg.romsRoot.c_str(), static_cast<char*>(nullptr));
                _exit(127);
            }
        }
        if (companionPid <= 0) { showToast("No se pudo iniciar myMadora"); return; }
        // The PIN is also shown in the settings row on the next activation.
        std::ifstream session(cfg.romsRoot + "/madora/companion-session.txt");
        std::string pin; std::getline(session, pin);
        if (!pin.empty()) {
            companionStatus("PIN " + pin);
            showToast("myMadora: " + SystemBackend::getIpAddress() + " · PIN " + pin);
        } else {
            companionStatus("Pulsa de nuevo para ver el PIN");
            showToast("Conexión iniciada. Pulsa de nuevo para ver el PIN");
        }
#else
        showToast("Disponible en la consola Linux");
#endif
    };
    settings.onCompanionStop = [&]() {
#ifdef __linux__
        if (companionPid > 0) { kill(companionPid, SIGTERM); waitpid(companionPid, nullptr, 0); companionPid = -1; }
        std::error_code ec; fs::remove(cfg.romsRoot + "/madora/companion-session.txt", ec);
#endif
        companionStatus("Desactivado"); showToast("myMadora desconectado");
    };
    settings.onOpenSearch = [&]() {
        keyboard.open("Search Settings (FN+X)", settings.searchQuery, false,
            [&](const std::string& q) { settings.searchQuery = q; },
            nullptr);
    };
    settings.onStartScraper = [&]() {
        const bool started = scraperWorker.start(cfg.romsRoot, cfg.romsRoot + "/madora/cache");
        if (started) showToast("Importación de metadatos iniciada");
        else showToast("La importación ya está en curso");
    };
    settings.onPauseScraper = [&]() { scraperWorker.togglePause(); };
    settings.onCancelScraper = [&]() { scraperWorker.cancel(); };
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
        persistNow();
    };
    settings.onSettingsChanged = [&]() { persistNow(); };
    auto refreshLockSettings = [&]() {
        settings.buildCategories(cfg, audio, cfg.romsRoot);
        for (int cat = 0; cat < static_cast<int>(settings.categories.size()); ++cat) {
            if (settings.categories[cat].id != "ui") continue;
            settings.selectedCat = cat;
            settings.selectedOpt = 0;
            for (int opt = 0; opt < static_cast<int>(settings.categories[cat].options.size()); ++opt) {
                if (settings.categories[cat].options[opt].id == "lock_pin_setup") {
                    settings.selectedOpt = opt;
                    break;
                }
            }
            break;
        }
        settings.inOptionsPane = false;
        settings.editingOption = false;
    };
    auto openPinSetup = [&]() {
        keyboard.open("Nuevo PIN de 6 dígitos", "", true,
            [&](const std::string& pin) {
                const bool validPin = pin.size() == 6 && std::all_of(pin.begin(), pin.end(),
                    [](unsigned char c) { return c >= '0' && c <= '9'; });
                if (!validPin) { showToast("El PIN debe tener exactamente 6 números"); return; }
                keyboard.open("Confirma el PIN", "", true,
                    [&, pin](const std::string& confirmation) {
                        if (confirmation != pin) { showToast("Los PIN no coinciden; vuelve a intentarlo"); return; }
                        cfg.pinCode = pin;
                        persistNow();
                        refreshLockSettings();
                        showToast("PIN de bloqueo guardado");
                    }, nullptr);
            }, nullptr);
    };
    settings.onConfigureLockPin = [&]() {
        if (cfg.pinCode.empty()) { openPinSetup(); return; }
        keyboard.open("PIN actual", "", true,
            [&](const std::string& currentPin) {
                if (currentPin != cfg.pinCode) { showToast("PIN incorrecto"); return; }
                openPinSetup();
            }, nullptr);
    };
    settings.onRemoveLockPin = [&]() {
        if (cfg.pinCode.empty()) { showToast("No hay un PIN configurado"); return; }
        keyboard.open("Confirma el PIN actual", "", true,
            [&](const std::string& currentPin) {
                if (currentPin != cfg.pinCode) { showToast("PIN incorrecto"); return; }
                cfg.pinCode.clear();
                persistNow();
                refreshLockSettings();
                showToast("PIN de bloqueo eliminado");
            }, nullptr);
    };
    settings.onRetroArchApplyResult = [&](bool applied) {
        if (!applied) showToast("No se aplicó: no se encontró una configuración de RetroArch editable");
    };
    settings.onAudioOutputApplyResult = [&](bool applied) {
        if (!applied) showToast("Esta consola no ofrece esa ruta de audio");
    };
    settings.onAppearanceChanged = [&]() {
        theme = ThemeColors::fromConfig(cfg.darkMode, cfg.accentIdx, cfg.bgStyleIdx, cfg.glassTransparency);
        persistNow();
    };
    settings.onIconSizeChanged = [&](int sz) {
        home.iconSizeMode = sz;
        home.scrollX.snap(0.0f);
        persistNow();
    };
    settings.onOpenSetAvatar = [&]() {
        settings.anim.close();
        avatarReturnState = ScreenState::Settings;
        filesView.openAvatar(cfg.romsRoot);
        state = ScreenState::Files;
    };
    settings.onOpenRenameProfile = [&]() {
        const std::string oldName = cfg.activeUser;
        keyboard.open("Cambiar nombre de usuario", oldName, false,
            [&](const std::string& raw) {
                const std::string nextName = normalizeUserName(raw);
                if (nextName.empty() || nextName == oldName) return;
                const std::string nextPath = usersDir + "/" + nextName + ".cfg";
                if (fs::exists(nextPath)) { showToast("Ese usuario ya existe"); return; }
                persistNow();
                std::error_code ec;
                fs::rename(cfgPath, nextPath, ec);
                if (ec) { showToast("No se pudo cambiar el nombre"); return; }
                cfg.activeUser = nextName;
                cfgPath = nextPath;
                for (auto& user : usersList) if (user == oldName) user = nextName;
                std::sort(usersList.begin(), usersList.end());
                settings.buildCategories(cfg, audio, cfg.romsRoot);
                persistNow();
                showToast("Nombre de usuario actualizado");
            }, nullptr);
    };
    settings.onOpenLockScreenWallpaper = [&]() {
        settings.anim.close();
        filesView.openLockScreenWallpaper(cfg.romsRoot);
        state = ScreenState::Files;
    };
    settings.onOpenWallpaper = [&]() {
        settings.anim.close();
        filesView.open(cfg.romsRoot);
        state = ScreenState::Files;
    };
    settings.onOpenSetIcon = [&]() {
        auto visible = home.filteredItems(allItems, cfg.pinnedIds, cfg.recentIds);
        if (home.selectedIdx < 0 || home.selectedIdx >= static_cast<int>(visible.size()) || visible[home.selectedIdx].id == "apps_drawer") {
            showToast("Selecciona primero un juego en Home");
            return;
        }
        targetIconId = visible[home.selectedIdx].id;
        settings.anim.close();
        filesView.openAppIcon(cfg.romsRoot);
        state = ScreenState::Files;
    };
    settings.onRefreshPorts = [&]() {
        rebuildItems();
        showToast("Ports & Covers reloaded!");
    };
    settings.onCheckPortUpdates = [&]() { startPortCheck(true); };
    settings.onLaunchPortMaster = [&]() {
        std::string pm = findPortMasterScript();
        if (!pm.empty()) {
            settings.anim.close();
            AppItem pmItem;
            pmItem.id = "ports_hub"; pmItem.title = "PortMaster"; pmItem.launchCmd = pm;
            requestGameLaunch(pmItem, false, ScreenState::Home);
        } else {
            audio.play("error");
            showToast("PortMaster.sh not found");
        }
    };
    settings.onLaunchTool = [&](const std::string& toolPath) {
        settings.anim.close();
        AppItem tItem;
        tItem.id = "tool"; tItem.title = fs::path(toolPath).stem().string(); tItem.launchCmd = toolPath;
        requestGameLaunch(tItem, false, ScreenState::Home);
    };
    auto launchMadoraUpdater = [&]() {
        const std::string updater = assetsRoot + "/package_update.sh";
        if (!fs::is_regular_file(updater)) {
            showToast("Actualizador no incluido en esta instalación");
            audio.play("error");
            return;
        }
        addNotification("Se inició la actualización de Madora");
        settings.anim.close();
        AppItem updaterItem;
        updaterItem.id = "madora_update";
        updaterItem.title = "Actualizar Madora";
        updaterItem.launchCmd = "env MADORA_UPDATE_ROOT=" + EmulatorManager::shellQuote(cfg.romsRoot) + " /bin/bash " + EmulatorManager::shellQuote(updater) + " " + EmulatorManager::shellQuote(cfg.romsRoot) + " install";
        requestGameLaunch(updaterItem, true, ScreenState::Home);
    };
    settings.onUpdateMadora = [&]() {
        if (shopView.updateReady(cfg.romsRoot)) launchMadoraUpdater();
        else if (updateCheckStatus == 3) { shopView.open(assetsRoot, cfg.romsRoot, true); settings.anim.close(); state=ScreenState::Shop; }
        else startUpdateCheck(true);
    };
    settings.onOpenLockscreen = [&]() {
        settings.anim.close();
        enterLockscreen();
    };
    settings.onSwitchProfile = [&]() {
        settings.anim.close();
        usersList = scanUsers(usersDir);
        if (usersList.empty()) usersList.push_back("m");
        userAvatarPaths = scanUserAvatars(usersDir, usersList);
        lockView.selectedProfile = 0;
        lockView.profileAnim.open();
        state = ScreenState::ProfileSelect;
    };
    settings.onQuitApp = [&]() {
        persistNow();
        restartRequested = true;
        running = false;
    };
    settings.onFactoryReset = [&]() { factoryResetRequested = true; };
    settings.onSuspendAnim = [&]() {
        persistNow();
        settings.anim.close();
        audio.pauseBgm();
        audio.play("back");
        powerFadeAlpha = 0.0f;
        state = ScreenState::SystemSuspendFadeOut;
    };
    settings.onRebootAnim = [&]() {
        persistNow();
        settings.anim.close();
        audio.pauseBgm();
        audio.play("back");
        powerFadeAlpha = 0.0f;
        state = ScreenState::RebootFadeOut;
    };
    settings.onShutdownAnim = [&]() {
        persistNow();
        settings.anim.close();
        audio.pauseBgm();
        audio.play("back");
        powerFadeAlpha = 0.0f;
        state = ScreenState::PowerOffFadeOut;
    };

    filesView.onRunScript = [&](const std::string& sh) {
        filesView.anim.close();
        AppItem fItem; fItem.id = "script"; fItem.title = fs::path(sh).stem().string(); fItem.launchCmd = sh;
        requestGameLaunch(fItem, false, ScreenState::Home);
    };
    filesView.onSetWallpaper = [&](const std::string& img) {
        cfg.wallpaperPath = img;
        persistNow();
        filesView.anim.close();
        state = ScreenState::Settings;
        settings.buildCategories(cfg, audio, cfg.romsRoot);
        settings.openCategory("ui");
        settings.anim.open();
        showToast("Fondo de pantalla guardado");
    };
    filesView.onSetAvatar = [&](const std::string& img) {
        cfg.avatarPath = img;
        if (avatarReturnState != ScreenState::Oobe) persistNow();
        userAvatarPaths[cfg.activeUser] = img;
        filesView.anim.close();
        state = avatarReturnState;
        if (state == ScreenState::Settings) {
            settings.buildCategories(cfg, audio, cfg.romsRoot);
            settings.anim.open();
        }
        showToast("Foto de perfil actualizada");
    };
    filesView.onSetIcon = [&](const std::string& img) {
        std::string safeId = targetIconId;
        for (char& c : safeId) if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-')) c = '_';
        const std::string dir = cfg.romsRoot + "/madora/icons";
        std::error_code ec;
        fs::create_directories(dir, ec);
        fs::path ext = fs::path(img).extension();
        std::string dest = dir + "/" + safeId + ext.string();
        fs::copy_file(img, dest, fs::copy_options::overwrite_existing, ec);
        if (ec) showToast("No se pudo copiar el icono");
        else { rebuildItems(); showToast("Icono actualizado"); }
        filesView.anim.close();
        state = ScreenState::Home;
    };
    filesView.onSetAppBackground = [&](const std::string& img) {
        std::string safeId = targetIconId;
        for (char& c : safeId) if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-')) c = '_';
        const std::string dir = cfg.romsRoot + "/madora/backgrounds";
        std::error_code ec;
        fs::create_directories(dir, ec);
        const std::string dest = dir + "/" + safeId + fs::path(img).extension().string();
        fs::copy_file(img, dest, fs::copy_options::overwrite_existing, ec);
        if (ec) showToast("No se pudo copiar la carátula");
        else { rebuildItems(); showToast("Carátula de fondo actualizada"); }
        filesView.anim.close();
        state = ScreenState::Home;
    };
    filesView.onSetLockScreenWallpaper = [&](const std::string& img) {
        cfg.lockscreenWallpaperPath = img;
        persistNow();
        filesView.anim.close();
        settings.buildCategories(cfg, audio, cfg.romsRoot);
        settings.anim.open();
        state = ScreenState::Settings;
        showToast("Fondo de bloqueo actualizado");
    };

    settings.buildCategories(cfg, audio, cfg.romsRoot);
    {
        std::ifstream commitFile(assetsRoot + "/version.txt");
        std::string commit;
        if (commitFile && std::getline(commitFile, commit)) settings.setSoftwareCommit(commit);
    }
    startUpdateCheck(false);
    startPortCheck(false);

    std::vector<std::string> lockVideoFrames;
    const std::string lockFramesDir = assetsRoot + "/lockscreen/frames";
    std::error_code lockFrameEc;
    if (fs::is_directory(lockFramesDir, lockFrameEc)) {
        for (const auto& entry : fs::directory_iterator(lockFramesDir, lockFrameEc))
            if (entry.is_regular_file() && entry.path().extension() == ".jpg") lockVideoFrames.push_back(entry.path().string());
        std::sort(lockVideoFrames.begin(), lockVideoFrames.end());
    }
    float lockFrameTimer = 0.0f;
    size_t lockFrameIndex = 0;

    Uint64 lastTick = SDL_GetPerformanceCounter();
    Uint64 freq = SDL_GetPerformanceFrequency();
    std::string wifiSsid;
    bool wifiConnected = SystemBackend::isWifiConnected(wifiSsid);
    int batteryPct = SystemBackend::getBatteryPercent();
    float statusPollTimer = 0.0f;
    float updateAutoCheckTimer = 0.0f;
    float portAutoCheckTimer = 0.0f;
    std::vector<NavAction> actions;

    while (running) {
        const Uint64 frameStart = SDL_GetPerformanceCounter();
        refreshUpdateCheck();
        refreshPortCheck();
        Uint64 now = SDL_GetPerformanceCounter();
        float dt = static_cast<float>(now - lastTick) / static_cast<float>(freq);
        if (dt > 0.05f) dt = 0.05f;
        lastTick = now;
        shopView.poll(dt);

        const float sheetTarget = (notificationsOpen || controlCenterOpen) ? 1.0f : 0.0f;
        bottomSheetVelocity += (230.0f * (sheetTarget - bottomSheetProgress) - 22.0f * bottomSheetVelocity) * dt;
        bottomSheetProgress = std::max(0.0f, std::min(1.08f, bottomSheetProgress + bottomSheetVelocity * dt));
        if (std::fabs(sheetTarget - bottomSheetProgress) < 0.002f && std::fabs(bottomSheetVelocity) < 0.02f) {
            bottomSheetProgress = sheetTarget;
            bottomSheetVelocity = 0.0f;
        }
        const float notificationOffsetTarget = static_cast<float>(selectedNotification * 262);
        notificationCarouselVelocity += (210.0f * (notificationOffsetTarget - notificationCarouselOffset) - 17.0f * notificationCarouselVelocity) * dt;
        notificationCarouselOffset += notificationCarouselVelocity * dt;
        if (std::fabs(notificationOffsetTarget - notificationCarouselOffset) < 0.1f && std::fabs(notificationCarouselVelocity) < 0.2f) {
            notificationCarouselOffset = notificationOffsetTarget;
            notificationCarouselVelocity = 0.0f;
        }
        if (state == ScreenState::Lockscreen && suspendedPid <= 0 && !lockVideoFrames.empty()) {
            lockFrameTimer += dt;
            if (lockFrameTimer >= 0.125f) {
                const int steps = static_cast<int>(lockFrameTimer / 0.125f);
                lockFrameIndex = (lockFrameIndex + static_cast<size_t>(steps)) % lockVideoFrames.size();
                lockFrameTimer = std::fmod(lockFrameTimer, 0.125f);
            }
        }

        statusPollTimer += dt;
        updateAutoCheckTimer += dt;
        portAutoCheckTimer += dt;
        if (updateAutoCheckTimer >= 6.0f * 60.0f * 60.0f && updateCheckPid <= 0) {
            updateAutoCheckTimer = 0.0f;
            startUpdateCheck(false);
        }
        if (portAutoCheckTimer >= 6.0f * 60.0f * 60.0f && portCheckPid <= 0) {
            portAutoCheckTimer = 0.0f;
            startPortCheck(false);
        }
        const char* softwareStatus = updateCheckStatus == 1 ? "Buscando…" :
            updateCheckStatus == 2 ? "Actualizada" : updateCheckStatus == 3 ? "Actualización disponible" :
            updateCheckStatus == 4 ? "Sin conexión" : updateCheckStatus == 5 ? "No se pudo comprobar" : "Buscar";
        settings.setSoftwareUpdateStatus(softwareStatus);
        if (statusPollTimer >= 5.0f) {
            statusPollTimer = 0.0f;
            wifiConnected = SystemBackend::isWifiConnected(wifiSsid);
            batteryPct = SystemBackend::getBatteryPercent();
        }

        bool quitEv = false;
        input.poll(dt, actions, quitEv);
        if (state == ScreenState::Lockscreen && suspendedPid <= 0 && cfg.pinCode.empty()) {
            if (input.confirmHeld) {
                lockUnlockHoldProgress = std::min(1.0f, lockUnlockHoldProgress + dt / 0.85f);
                if (lockUnlockHoldProgress >= 1.0f && !lockUnlockHoldFired) {
                    actions.push_back(NavAction::A);
                    lockUnlockHoldFired = true;
                }
            } else {
                lockUnlockHoldProgress = 0.0f;
                lockUnlockHoldFired = false;
            }
        } else {
            lockUnlockHoldProgress = 0.0f;
            lockUnlockHoldFired = false;
        }
        if (quitEv) running = false;
        if (!actions.empty() || quitEv) inactivitySeconds = 0.0f;
        else if (state == ScreenState::Home) inactivitySeconds += dt;

        for (NavAction act : actions) {
            if (act == NavAction::VolUp || act == NavAction::VolDown) {
                cfg.systemVolume = std::max(0, std::min(100, cfg.systemVolume + (act == NavAction::VolUp ? 5 : -5)));
                audio.setMasterVolume(cfg.systemVolume);
                SystemBackend::setSystemVolume(cfg.systemVolume);
                hudLabel = "Vol " + std::to_string(cfg.systemVolume) + "%";
                hudIsVolume = true;
                hudFill.target = cfg.systemVolume / 100.0f;
                hudTimer = 1.6f;
                audio.play("move");
                persistNow();
                continue;
            }
            if (act == NavAction::BrightUp || act == NavAction::BrightDown) {
                cfg.brightness = std::max(10, std::min(100, cfg.brightness + (act == NavAction::BrightUp ? 10 : -10)));
                SystemBackend::setBrightness(cfg.brightness);
                hudLabel = "Bright " + std::to_string(cfg.brightness) + "%";
                hudIsVolume = false;
                hudFill.target = cfg.brightness / 100.0f;
                hudTimer = 1.6f;
                audio.play("move");
                persistNow();
                continue;
            }

            if (state == ScreenState::BootIntro) {
                if (act == NavAction::A) {
                    bootTimer = 3.1f;
                }
                continue;
            }
            if (state == ScreenState::PowerOffFadeOut || state == ScreenState::RebootFadeOut ||
                state == ScreenState::SystemSuspendFadeOut || state == ScreenState::ScreenSleepFadeOut) {
                continue;
            }
            if (keyboard.anim.active) {
                keyboard.handleAction(act, audio);
                continue;
            }

            if (state == ScreenState::ScreenAsleep) {
                if (act != NavAction::PowerTap) continue;
                SystemBackend::setBrightness(cfg.brightness);
                audio.resumeBgm();
                audio.play("select");
                enterLockscreen();
                wakeFadeAlpha = 1.0f;
                continue;
            }
            if (act == NavAction::PowerTap) {
                audio.pauseBgm();
                powerFadeAlpha = 0.0f;
                state = ScreenState::ScreenSleepFadeOut;
                continue;
            }

            if (state == ScreenState::Oobe) {
                const int step = lockView.oobeStep;
                auto selectOobeAvatar = [&]() {
                    static const char* avatars[] = {"1F60A.png", "1F60E.png", "1F60D.png", "1F680.png", "1F3AE.png", "1F47E.png"};
                    cfg.avatarPath = assetsRoot + "/avatars/" + avatars[lockView.oobeAvatarIndex % 6];
                };
                if ((act == NavAction::B) && step > 0) {
                    audio.play("back");
                    lockView.setOobeStep(step - 1);
                    if (step - 1 == 5) lockView.oobeChoice = cfg.darkMode ? 1 : 0;
                    else if (step - 1 == 6) lockView.oobeChoice = cfg.language == "English" ? 1 : 0;
                } else if ((step == 1) && (act == NavAction::Left || act == NavAction::Right)) {
                    lockView.oobeAvatarIndex = (lockView.oobeAvatarIndex + (act == NavAction::Right ? 1 : 5)) % 6;
                    selectOobeAvatar(); audio.play("move");
                } else if (step == 1 && act == NavAction::Y) {
                    avatarReturnState = ScreenState::Oobe;
                    filesView.openAvatar(cfg.romsRoot);
                    state = ScreenState::Files;
                } else if (step == 8 && act == NavAction::Y) {
                    audio.play("select"); lockView.setOobeStep(9);
                } else if (step == 3 && (act == NavAction::Left || act == NavAction::Right)) {
                    lockView.oobeAgeIndex = (lockView.oobeAgeIndex + (act == NavAction::Right ? 1 : 3)) % 4;
                    static const char* ages[] = {"Prefiero no indicarla", "Menos de 13", "13–17", "18 o más"};
                    cfg.profileAge = ages[lockView.oobeAgeIndex]; audio.play("move");
                } else if ((step == 5 || step == 6) && (act == NavAction::Left || act == NavAction::Right)) {
                    lockView.oobeChoice = 1 - lockView.oobeChoice;
                    if (step == 5) {
                        cfg.darkMode = lockView.oobeChoice == 1;
                        theme = ThemeColors::fromConfig(cfg.darkMode, cfg.accentIdx, cfg.bgStyleIdx, cfg.glassTransparency);
                    }
                    audio.play("move");
                } else if (step == 7 && (act == NavAction::Left || act == NavAction::Right)) {
                    lockView.oobeTimezoneIndex = (lockView.oobeTimezoneIndex + (act == NavAction::Right ? 1 : 4)) % 5;
                    static const char* zones[] = {"America/Bogota", "America/Mexico_City", "America/Argentina/Buenos_Aires", "Europe/Madrid", "UTC"};
                    cfg.timezone = zones[lockView.oobeTimezoneIndex];
#ifdef __linux__
                    setenv("TZ", cfg.timezone.c_str(), 1); tzset();
#endif
                    audio.play("move");
                } else if (step == 9 && (act == NavAction::Left || act == NavAction::Right)) {
                    lockView.oobeChoice = 1 - lockView.oobeChoice;
                    audio.play("move");
                } else if (step == 4 && (act == NavAction::Left || act == NavAction::Right)) {
                    std::vector<AppItem> candidates;
                    for (const auto& item : allItems) if (item.kind == ItemKind::RomGame || item.kind == ItemKind::PortGame) candidates.push_back(item);
                    if (!candidates.empty()) lockView.oobeFavoriteCursor = (lockView.oobeFavoriteCursor + (act == NavAction::Right ? 1 : static_cast<int>(candidates.size()) - 1)) % static_cast<int>(candidates.size());
                    audio.play("move");
                } else if (step == 4 && act == NavAction::Y) {
                    std::vector<AppItem> candidates;
                    for (const auto& item : allItems) if (item.kind == ItemKind::RomGame || item.kind == ItemKind::PortGame) candidates.push_back(item);
                    if (!candidates.empty()) {
                        const auto& id = candidates[lockView.oobeFavoriteCursor % candidates.size()].id;
                        auto it = std::find(cfg.favoriteIds.begin(), cfg.favoriteIds.end(), id);
                        if (it == cfg.favoriteIds.end()) cfg.favoriteIds.push_back(id); else cfg.favoriteIds.erase(it);
                        audio.play("select");
                    }
                } else if ((act == NavAction::A || act == NavAction::Start) && step == 2) {
                    keyboard.open("Nombre de perfil", cfg.activeUser.empty() ? "Jugador" : cfg.activeUser, false,
                        [&](const std::string& uname) {
                            std::string finalName = normalizeUserName(uname);
                            if (finalName.empty()) { showToast("Escribe un nombre para continuar"); return; }
                            if (fs::exists(usersDir + "/" + finalName + ".cfg") && finalName != cfg.activeUser) { showToast("Ese nombre ya existe"); return; }
                            cfg.activeUser = finalName;
                            lockView.setOobeStep(3);
                        }, nullptr);
                } else if (step == 9 && act == NavAction::A) {
                    AppItem packageAction;
                    packageAction.id = lockView.oobeChoice ? "madora_update" : "ports_hub";
                    packageAction.title = lockView.oobeChoice ? "Actualizar Madora" : "PortMaster";
                    packageAction.launchCmd = lockView.oobeChoice ? assetsRoot + "/update_madora.sh" : findPortMasterScript();
                    if (packageAction.launchCmd.empty() || !fs::is_regular_file(packageAction.launchCmd)) {
                        showToast(lockView.oobeChoice ? "Actualizador no incluido" : "PortMaster.sh no encontrado");
                        audio.play("error");
                    } else requestGameLaunch(packageAction, false, ScreenState::Oobe);
                } else if (step == 9 && act == NavAction::Y) {
                    audio.play("select"); lockView.setOobeStep(10);
                } else if (act == NavAction::A || act == NavAction::Start) {
                    if (step == 1) selectOobeAvatar();
                    if (step == 5) cfg.darkMode = lockView.oobeChoice == 1;
                    if (step == 6) cfg.language = lockView.oobeChoice == 0 ? "Español" : "English";
                    if (step == 8) {
                        std::string wifi = SystemBackend::findDarkosWifiScript();
                        if (!wifi.empty()) { AppItem w; w.id = "oobe_wifi"; w.title = "Wi-Fi"; w.launchCmd = wifi; requestGameLaunch(w, false, ScreenState::Oobe); }
                        else showToast("Configura Wi-Fi más tarde en Ajustes");
                    }
                    if (step == 9) showToast("PortMaster y Actualizar Madora están disponibles desde Inicio");
                    if (step == 4) {
                        std::vector<AppItem> candidates;
                        for (const auto& item : allItems) if (item.kind == ItemKind::RomGame || item.kind == ItemKind::PortGame) candidates.push_back(item);
                        if (!candidates.empty() && cfg.favoriteIds.empty()) cfg.favoriteIds.push_back(candidates[lockView.oobeFavoriteCursor % candidates.size()].id);
                    }
                    if (step == LockAndProfileView::OOBE_STEPS - 1) {
                        const std::string finalName = normalizeUserName(cfg.activeUser);
                        cfg.activeUser = finalName.empty() ? "Jugador" : finalName;
                        for (const auto& favorite : cfg.favoriteIds)
                            if (std::find(cfg.pinnedIds.begin(), cfg.pinnedIds.end(), favorite) == cfg.pinnedIds.end()) cfg.pinnedIds.push_back(favorite);
                        std::ofstream fOobe(oobeFlagPath); if (fOobe.is_open()) fOobe << "1\n";
                        usersList = {cfg.activeUser}; cfgPath = usersDir + "/" + cfg.activeUser + ".cfg";
                        persistNow(); rebuildItems(); settings.buildCategories(cfg, audio, cfg.romsRoot); state = ScreenState::Home;
                    } else {
                        audio.play("select");
                        lockView.setOobeStep(step + 1);
                        if (step + 1 == 5) lockView.oobeFavoriteCursor = 0;
                        if (step + 1 == 5 || step + 1 == 6 || step + 1 == 9) lockView.oobeChoice = 0;
                        if (step + 1 == 7) lockView.oobeTimezoneIndex = 0;
                    }
                }
                continue;
            }

            if (state == ScreenState::ProfileSelect) {
                bool canAdd = (static_cast<int>(usersList.size()) < LockAndProfileView::MAX_USERS);
                int total = static_cast<int>(usersList.size()) + (canAdd ? 1 : 0);
                if (act == NavAction::Left) {
                    lockView.selectedProfile = (lockView.selectedProfile - 1 + total) % total;
                    audio.play("move");
                } else if (act == NavAction::Right) {
                    lockView.selectedProfile = (lockView.selectedProfile + 1) % total;
                    audio.play("move");
                } else if (act == NavAction::Up && total > 5) {
                    lockView.selectedProfile = (lockView.selectedProfile - 5 + total) % total;
                    audio.play("move");
                } else if (act == NavAction::Down && total > 5) {
                    lockView.selectedProfile = (lockView.selectedProfile + 5) % total;
                    audio.play("move");
                } else if (act == NavAction::A) {
                    audio.play("select");
                    if (lockView.selectedProfile < (int)usersList.size()) {
                        const std::string selectedUser = usersList[lockView.selectedProfile];
                        switchToProfile(selectedUser);
                        if (!cfg.pinCode.empty()) enterLockscreen();
                        else animateProfileHome(selectedUser);
                    } else if (canAdd) {
                        keyboard.open("Nuevo Usuario (Max 9)", "", false,
                            [&](const std::string& uname) {
                                std::string safeName = normalizeUserName(uname);
                                bool exists = std::find(usersList.begin(), usersList.end(), safeName) != usersList.end();
                                if (!safeName.empty() && !exists && (int)usersList.size() < LockAndProfileView::MAX_USERS) {
                                    usersList.push_back(safeName);
                                    switchToProfile(safeName);
                                    animateProfileHome(safeName);
                                } else showToast(exists ? "Ese usuario ya existe" : "Nombre no válido o máximo de 9 usuarios");
                            },
                            nullptr);
                    }
                } else if (act == NavAction::B) {
                    audio.play("back");
                    animateProfileHome(cfg.activeUser);
                }
                continue;
            }

            if (state == ScreenState::Lockscreen) {
                if (suspendedPid > 0) {
                    if (act == NavAction::X) {
                        queuedLaunchItem = AppItem{};
                        queuedIsRom = false;
                        queuedReturnState = ScreenState::Home;
                        lockView.suspendBtnIdx = 0;
                        state = ScreenState::SuspendPrompt;
                    } else if (act == NavAction::FunctionTap || act == NavAction::A) {
                        resumeSuspendedGame();
                    } else if (act == NavAction::B) {
                        subPopup.active = false;
                        subPopup.closing = false;
                        home.dockIdx = -1;
                        home.profileFocus = 0;
                        home.selectedIdx = 0;
                        home.scrollX.snap(0.0f);
                        state = ScreenState::Home;
                        unlockFade = 1.0f;
                        audio.play("back");
                    }
                    continue;
                }

                // Console lockscreen (no game suspended): 6-digit controller PIN keypad
                auto unlockConsole = [&]() {
                    lockView.pinInput.clear();
                    lockView.pinHelpVisible = false;
                    subPopup.active = false;
                    subPopup.closing = false;
                    home.dockIdx = -1;
                    home.profileFocus = 0;
                    home.selectedIdx = 0;
                    home.scrollX.snap(0.0f);
                    state = ScreenState::Home;
                    unlockFade = 1.0f;
                    audio.play("select");
                };

                if (cfg.pinCode.empty()) {
                    if ((act == NavAction::A && lockUnlockHoldProgress >= 1.0f) || act == NavAction::FunctionTap || act == NavAction::Start) {
                        unlockConsole();
                    } else if (act == NavAction::X) {
                        audio.play("select");
                        usersList = scanUsers(usersDir);
                        if (usersList.empty()) usersList.push_back("m");
                        userAvatarPaths = scanUserAvatars(usersDir, usersList);
                        lockView.selectedProfile = 0;
                        lockView.profileAnim.open();
                        state = ScreenState::ProfileSelect;
                    } else if (act == NavAction::Select) {
                        lockView.pinHelpVisible = !lockView.pinHelpVisible;
                        audio.play("move");
                    }
                } else {
                    auto movePinCursor = [&](int dx, int dy) {
                        const int col = lockView.pinSelectedKey % 3;
                        const int row = lockView.pinSelectedKey / 3;
                        const int nextCol = (col + dx + 3) % 3;
                        const int nextRow = (row + dy + 4) % 4;
                        lockView.pinSelectedKey = nextRow * 3 + nextCol;
                        audio.play("move");
                    };
                    if (act == NavAction::Up) movePinCursor(0, -1);
                    else if (act == NavAction::Down) movePinCursor(0, 1);
                    else if (act == NavAction::Left) movePinCursor(-1, 0);
                    else if (act == NavAction::Right) movePinCursor(1, 0);
                    else if (act == NavAction::B) {
                        if (!lockView.pinInput.empty()) {
                            lockView.pinInput.pop_back();
                            audio.play("back");
                        }
                    } else if (act == NavAction::X && lockView.pinInput.empty()) {
                        audio.play("select");
                        usersList = scanUsers(usersDir);
                        if (usersList.empty()) usersList.push_back("m");
                        userAvatarPaths = scanUserAvatars(usersDir, usersList);
                        lockView.selectedProfile = 0;
                        lockView.profileAnim.open();
                        state = ScreenState::ProfileSelect;
                    } else if (act == NavAction::Select) {
                        lockView.pinHelpVisible = !lockView.pinHelpVisible;
                        audio.play("move");
                    } else if (act == NavAction::A) {
                        static const char* pinKeys[12] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "BACK", "0", "HELP"};
                        const int key = std::max(0, std::min(11, lockView.pinSelectedKey));
                        if (key == 9) {
                            if (!lockView.pinInput.empty()) lockView.pinInput.pop_back();
                            audio.play("back");
                        } else if (key == 11) {
                            lockView.pinHelpVisible = !lockView.pinHelpVisible;
                            audio.play("move");
                        } else if (lockView.pinInput.size() < 6) {
                            lockView.pinInput.push_back(pinKeys[key][0]);
                            audio.play("select");
                            if (lockView.pinInput.size() == 6) {
                                if (lockView.pinInput == cfg.pinCode) unlockConsole();
                                else {
                                    lockView.pinInput.clear();
                                    audio.play("error");
                                    showToast("PIN incorrecto");
                                }
                            }
                        }
                    }
                }
                continue;
            }

            if (state == ScreenState::SuspendPrompt) {
                if (act == NavAction::Left || act == NavAction::Right) {
                    lockView.suspendBtnIdx = (lockView.suspendBtnIdx == 0) ? 1 : 0;
                    audio.play("move");
                } else if (act == NavAction::A) {
                    if (lockView.suspendBtnIdx == 0) {
#ifdef __linux__
                        if (suspendedPid > 0) {
                            const pid_t oldGameGroup = suspendedPid;
                            SessionManager::logEvent(cfg.romsRoot, "TERMINATE", "Closing suspended title=\"" + suspendedTitle + "\" session=" + std::to_string(oldGameGroup));
                            bool terminated = SessionManager::terminateSession(oldGameGroup);
                            if (!terminated) {
                                SessionManager::logEvent(cfg.romsRoot, "ERROR", "Failed to terminate session=" + std::to_string(oldGameGroup));
                                audio.play("error");
                                showToast("No se pudo cerrar el juego anterior");
                                continue;
                            }
                        }
#endif
                        clearSuspendedState();
                        const AppItem next = queuedLaunchItem;
                        const bool nextIsRom = queuedIsRom;
                        const ScreenState nextState = queuedReturnState;
                        queuedLaunchItem = AppItem{};
                        queuedIsRom = false;
                        if (!next.id.empty() || !next.launchCmd.empty()) {
                            requestGameLaunch(next, nextIsRom, nextState);
                        } else {
                            audio.resumeBgm();
                            audio.play("select");
                            state = ScreenState::Home;
                        }
                    } else {
                        audio.play("back");
                        queuedLaunchItem = AppItem{};
                        queuedIsRom = false;
                        state = queuedReturnState;
                    }
                } else if (act == NavAction::B) {
                    audio.play("back");
                    queuedLaunchItem = AppItem{};
                    queuedIsRom = false;
                    state = queuedReturnState;
                }
                continue;
            }

            if (act == NavAction::QuitCombo) {
                audio.play("back");
                if (state == ScreenState::EmulatorGames || state == ScreenState::FolderGames) {
                    closeSystemCarousel();
                } else if (state == ScreenState::FolderPicker) {
                    persistNow();
                    rebuildItems();
                    state = ScreenState::Home;
                } else if (state == ScreenState::MusicPlayer && musicView.anim.active) {
                    musicView.anim.close();
                    persistNow();
                    state = ScreenState::Home;
                } else if (state == ScreenState::Files && filesView.anim.active) {
                    filesView.anim.close();
                    state = ScreenState::Home;
                } else if (state == ScreenState::Settings && settings.anim.active) {
                    settings.anim.close();
                    persistNow();
                    state = ScreenState::Home;
                } else {
                    persistNow();
                    audio.pauseBgm();
                    powerFadeAlpha = 0.0f;
                    state = ScreenState::PowerOffFadeOut;
                }
                continue;
            }

            if (state == ScreenState::Shop) {
                if (!shopView.action(act)) { state = ScreenState::Home; rebuildItems(); }
                continue;
            }
            if (state == ScreenState::MusicPlayer && musicView.anim.active) {
                if (!musicView.handleAction(act, audio, cfg, persistNow)) {
                    persistNow();
                    state = ScreenState::Home;
                }
                continue;
            }
            if (state == ScreenState::Files && filesView.anim.active) {
                if (!filesView.handleAction(act, audio)) {
                    state = ScreenState::Home;
                }
                continue;
            }
            if (state == ScreenState::Settings && settings.anim.active) {
                if (act == NavAction::X) {
                    controlCenterOpen = !controlCenterOpen;
                    notificationsOpen = false;
                    controlCenterFocus = 0;
                    audio.play("select");
                    continue;
                }
                if (act == NavAction::NotificationTap || act == NavAction::Y) {
                    notificationsOpen = !notificationsOpen;
                    controlCenterOpen = false;
                    selectedNotification = 0;
                    audio.play("select");
                    continue;
                }
                if (controlCenterOpen || notificationsOpen) {
                    if (act == NavAction::B) { controlCenterOpen = notificationsOpen = false; continue; }
                    if (controlCenterOpen) {
                        if (act == NavAction::Up) controlCenterFocus = std::max(0, controlCenterFocus - 1);
                        if (act == NavAction::Down) controlCenterFocus = std::min(5, controlCenterFocus + 1);
                        if (act == NavAction::Left || act == NavAction::Right) {
                            int delta = act == NavAction::Right ? 5 : -5;
                            if (controlCenterFocus == 4) {
                                cfg.brightness = std::max(10, std::min(100, cfg.brightness + delta));
                                SystemBackend::setBrightness(cfg.brightness);
                            } else if (controlCenterFocus == 5) {
                                cfg.systemVolume = std::max(0, std::min(100, cfg.systemVolume + delta));
                                audio.setMasterVolume(cfg.systemVolume);
                                SystemBackend::setSystemVolume(cfg.systemVolume);
                            }
                            persistNow();
                        }
                    } else if (!notifications.empty()) {
                        if (act == NavAction::Up || act == NavAction::Left) selectedNotification = std::max(0, selectedNotification - 1);
                        if (act == NavAction::Down || act == NavAction::Right)
                            selectedNotification = std::min(static_cast<int>(notifications.size()) - 1, selectedNotification + 1);
                    }
                    continue;
                }
                bool handled = settings.handleAction(act, audio);
                if (factoryResetRequested) {
                    factoryResetRequested = false;
                    resetUiToDefaults();
                } else if (!handled) {
                    persistNow();
                    state = ScreenState::Home;
                }
                continue;
            }
            if (state == ScreenState::FolderPicker) {
                int n = static_cast<int>(allItems.size());
                if (n > 0 && activeFolderIdx >= 0 && activeFolderIdx < (int)cfg.folders.size()) {
                    auto& fIds = cfg.folders[activeFolderIdx].itemIds;
                    switch (act) {
                        case NavAction::Up:
                            pickerCursor = (pickerCursor - 1 + n) % n;
                            audio.play("move");
                            break;
                        case NavAction::Down:
                            pickerCursor = (pickerCursor + 1) % n;
                            audio.play("move");
                            break;
                        case NavAction::A: {
                            const std::string& tid = allItems[pickerCursor].id;
                            if (allItems[pickerCursor].kind != ItemKind::UserFolder) {
                                auto it = std::find(fIds.begin(), fIds.end(), tid);
                                if (it == fIds.end()) fIds.push_back(tid);
                                else fIds.erase(it);
                                persistNow();
                                audio.play("select");
                            }
                            break;
                        }
                        case NavAction::B:
                            audio.play("back");
                            persistNow();
                            rebuildItems();
                            state = ScreenState::Home;
                            break;
                        default: break;
                    }
                } else {
                    state = ScreenState::Home;
                }
                continue;
            }

            if (state == ScreenState::AppsDrawer) {
                refreshLibraryItems();
                if (appsDrawerIdx >= (int)libraryItems.size()) appsDrawerIdx=std::max(0,(int)libraryItems.size()-1);
                const int drawerCount = static_cast<int>(libraryItems.size());
                if (act == NavAction::L1 || act == NavAction::R1) {
                    home.drawerFilter = (home.drawerFilter + (act == NavAction::R1 ? 1 : 3)) % 4;
                    appsDrawerIdx=0; home.drawerScrollY.snap(0); audio.play("move"); continue;
                }
                if (customizePickerOpen) {
                    if (act == NavAction::Left || act == NavAction::Right || act == NavAction::Up || act == NavAction::Down) {
                        customizePickerChoice = 1 - customizePickerChoice;
                        audio.play("move");
                    } else if (act == NavAction::B) { customizePickerOpen = false; audio.play("back"); }
                    else if (act == NavAction::A) {
                        customizePickerOpen = false;
                        audio.play("select");
                        if (customizePickerChoice == 0) filesView.openAppIcon(cfg.romsRoot);
                        else filesView.openAppBackground(cfg.romsRoot);
                        state = ScreenState::Files;
                    }
                    continue;
                }
                if (act == NavAction::SearchCombo && appsDrawerIdx >= 0 && appsDrawerIdx < drawerCount && libraryItems[appsDrawerIdx].id != "apps_drawer") {
                    targetIconId = libraryItems[appsDrawerIdx].id;
                    customizeItemTitle = libraryItems[appsDrawerIdx].title;
                    customizePickerChoice = 0;
                    customizePickerOpen = true;
                    audio.play("select");
                } else if (act == NavAction::Left || act == NavAction::Right || act == NavAction::Up || act == NavAction::Down) {
                    int next = appsDrawerIdx;
                    if (act == NavAction::Left) next = std::max(0, appsDrawerIdx - 1);
                    if (act == NavAction::Right) next = std::min(drawerCount - 1, appsDrawerIdx + 1);
                    if (act == NavAction::Up) { home.drawerFilter=(home.drawerFilter+3)%4; next=0; }
                    if (act == NavAction::Down) { home.drawerFilter=(home.drawerFilter+1)%4; next=0; }
                    if (next >= drawerCount && drawerCount > 0) next = drawerCount - 1;
                    if (drawerCount > 0) appsDrawerIdx = next;
                    home.ensureDrawerVisible(appsDrawerIdx, drawerCount, 1);
                    audio.play("move");
                } else if (act == NavAction::Y && appsDrawerIdx >= 0 && appsDrawerIdx < drawerCount) {
                    const auto& item = libraryItems[appsDrawerIdx];
                    if (item.kind == ItemKind::RomGame || item.kind == ItemKind::PortGame || item.kind == ItemKind::CustomWidget) {
                        auto pin = std::find(cfg.pinnedIds.begin(), cfg.pinnedIds.end(), item.id);
                        if (pin == cfg.pinnedIds.end()) { cfg.pinnedIds.push_back(item.id); showToast("Fijado en Home: " + item.title); }
                        else { cfg.pinnedIds.erase(pin); showToast("Quitado de Home: " + item.title); }
                        persistNow(); rebuildItems();
                    } else showToast("Este elemento no se puede fijar en Home");
                    audio.play("select");
                } else if (act == NavAction::B) { audio.play("back"); subPopup.close(); state = ScreenState::Home; }
                else if (act == NavAction::A && appsDrawerIdx >= 0 && appsDrawerIdx < drawerCount) {
                    audio.play("select");
                    const auto item = libraryItems[appsDrawerIdx];
                    if (item.id == "drawer_home") { subPopup.close(); state = ScreenState::Home; }
                    else if (item.id == "drawer_portmaster") {
                        if (!item.launchCmd.empty()) { subPopup.close(); requestGameLaunch(item, false, ScreenState::Home); }
                        else showToast("No se encontró PortMaster");
                    } else if (item.id == "drawer_shop") { subPopup.close(); shopView.open(assetsRoot, cfg.romsRoot); state = ScreenState::Shop; }
                    else if (item.id == "drawer_online") { subPopup.close(); showToast("Madora Online: servicio aún no configurado"); state = ScreenState::Home; }
                    else if (item.id == "drawer_music") { subPopup.close(); openMusicPlayer(); }
                    else if (item.id == "drawer_files") { subPopup.close(); filesView.open(cfg.romsRoot); state = ScreenState::Files; }
                    else if (item.id == "drawer_settings") { subPopup.close(); settings.buildCategories(cfg, audio, cfg.romsRoot); settings.anim.open(); state = ScreenState::Settings; }
                    else {
                        if (item.kind == ItemKind::EmulatorSystem) {
                            currentEmuTitle = item.title;
                            currentEmuBackground = item.bgPath;
                            currentEmuIcon = item.iconPath;
                            currentRoms = EmulatorManager::scanSystemRoms(cfg.romsRoot, item.systemId, assetsRoot, cfg.preferences);
                            home.selectedIdx = 0;
                            home.scrollX.snap(0.0f);
                            subPopup.open();
                            state = ScreenState::EmulatorGames;
                        } else if (item.kind == ItemKind::UserFolder) {
                            int folderIdx = std::stoi(item.id.substr(7));
                            if (folderIdx >= 0 && folderIdx < (int)cfg.folders.size()) {
                                activeFolderIdx = folderIdx;
                                currentFolderTitle = cfg.folders[folderIdx].name;
                                currentFolderItems.clear();
                                for (const auto& id : cfg.folders[folderIdx].itemIds) {
                                    for (const auto& entry : allItems) if (entry.id == id) { currentFolderItems.push_back(entry); break; }
                                }
                                home.selectedIdx = 0;
                                home.scrollX.snap(0.0f);
                                subPopup.open();
                                state = ScreenState::FolderGames;
                            }
                        } else if (!item.launchCmd.empty()) {
                            subPopup.close();
                            requestGameLaunch(item, item.id.rfind("rom_", 0) == 0, ScreenState::Home);
                        } else {
                            showToast("Selecciona un juego instalado");
                        }
                    }
                }
                continue;
            }

            if (state == ScreenState::EmulatorGames || state == ScreenState::FolderGames) {
                auto& listRef = (state == ScreenState::EmulatorGames) ? currentRoms : currentFolderItems;
                int count = static_cast<int>(listRef.size());
                switch (act) {
                    case NavAction::Left:
                        if (count > 0) { home.selectedIdx = (home.selectedIdx - 1 + count) % count; home.hintCarouselStep(-1); }
                        home.ensureVisible(home.selectedIdx, count);
                        audio.play("move");
                        break;
                    case NavAction::Right:
                        if (count > 0) { home.selectedIdx = (home.selectedIdx + 1) % count; home.hintCarouselStep(1); }
                        home.ensureVisible(home.selectedIdx, count);
                        audio.play("move");
                        break;
                    case NavAction::Down:
                        // The games view is a single horizontal carousel.
                        break;
                    case NavAction::Up:
                        break;
                    case NavAction::Y:
                        if (state == ScreenState::EmulatorGames && count > 0 && home.selectedIdx < count) {
                            const std::string& rid = listRef[home.selectedIdx].id;
                            auto it = std::find(cfg.pinnedIds.begin(), cfg.pinnedIds.end(), rid);
                            if (it == cfg.pinnedIds.end()) {
                                cfg.pinnedIds.push_back(rid);
                                showToast("Pinned to Home: " + listRef[home.selectedIdx].title);
                            } else {
                                cfg.pinnedIds.erase(it);
                                showToast("Unpinned from Home");
                            }
                            persistNow();
                            rebuildItems();
                            audio.play("select");
                        }
                        break;
                    case NavAction::A:
                        if (count > 0 && home.selectedIdx < count) {
                            bool isR = (listRef[home.selectedIdx].kind == ItemKind::RomGame || listRef[home.selectedIdx].id.rfind("rom_", 0) == 0);
                            requestGameLaunch(listRef[home.selectedIdx], isR, state);
                        }
                        break;
                    case NavAction::B:
                        audio.play("back");
                        closeSystemCarousel();
                        break;
                    default: break;
                }
                continue;
            }

            if (state == ScreenState::Home) {
                auto visible = home.filteredItems(allItems, cfg.pinnedIds, cfg.recentIds);
                if (act == NavAction::ScreenshotCombo) {
                    const std::string dir = cfg.romsRoot + "/madora/screenshots";
                    std::error_code ec;
                    fs::create_directories(dir, ec);
                    const std::string filename = dir + "/Madora-" + std::to_string(static_cast<unsigned long long>(std::time(nullptr))) + ".bmp";
                    SDL_Surface* frame = SDL_CreateRGBSurfaceWithFormat(0, 640, 480, 32, SDL_PIXELFORMAT_RGBA32);
                    const bool captured = frame && SDL_RenderReadPixels(renderer, nullptr, SDL_PIXELFORMAT_RGBA32, frame->pixels, frame->pitch) == 0;
                    const bool saved = captured && !ec && SDL_SaveBMP(frame, filename.c_str()) == 0;
                    if (frame) SDL_FreeSurface(frame);
                    showToast(saved ? "Captura guardada en Madora/screenshots" : "No se pudo guardar la captura");
                    if (saved) audio.play("select"); else audio.play("error");
                    continue;
                }
                int count = static_cast<int>(visible.size());
                if (controlCenterOpen) {
                    if (act == NavAction::B || act == NavAction::X) {
                        controlCenterOpen = false;
                        audio.play("back");
                    } else if (act == NavAction::Up) {
                        controlCenterFocus = std::max(0, controlCenterFocus - 1);
                    } else if (act == NavAction::Down) {
                        controlCenterFocus = std::min(5, controlCenterFocus + 1);
                    } else if (act == NavAction::Left || act == NavAction::Right) {
                        const int delta = act == NavAction::Right ? 5 : -5;
                        if (controlCenterFocus == 4) {
                            cfg.brightness = std::max(10, std::min(100, cfg.brightness + delta));
                            SystemBackend::setBrightness(cfg.brightness);
                        } else if (controlCenterFocus == 5) {
                            cfg.systemVolume = std::max(0, std::min(100, cfg.systemVolume + delta));
                            audio.setMasterVolume(cfg.systemVolume);
                            SystemBackend::setSystemVolume(cfg.systemVolume);
                        }
                        persistNow();
                    } else if (act == NavAction::A) {
                        if (controlCenterFocus == 0) {
                            cfg.wifiEnabled = !cfg.wifiEnabled;
                            SystemBackend::setWifiEnabled(cfg.wifiEnabled);
                        } else if (controlCenterFocus == 1) cfg.nightMode = !cfg.nightMode;
                        else if (controlCenterFocus == 2) {
                            cfg.uiSoundsEnabled = !cfg.uiSoundsEnabled;
                            audio.setSfxEnabled(cfg.uiSoundsEnabled);
                        } else if (controlCenterFocus == 3) {
                            cfg.powerSaver = !cfg.powerSaver;
                            SystemBackend::setPowerSaver(cfg.powerSaver);
                        }
                        persistNow();
                        audio.play("select");
                    }
                    continue;
                }
                if (notificationsOpen) {
                    const int maxFocus = std::max(0, std::min(7, static_cast<int>(notifications.size()) - 1));
                    if ((act == NavAction::Left || act == NavAction::Up) && selectedNotification > 0) { --selectedNotification; audio.play("move"); }
                    else if ((act == NavAction::Right || act == NavAction::Down) && selectedNotification < maxFocus) { ++selectedNotification; audio.play("move"); }
                    else if (act == NavAction::A) {
                        audio.play("select");
                        if (selectedNotification >= 0 && selectedNotification < static_cast<int>(notifications.size())) {
                            std::string selected = notifications[selectedNotification];
                            std::transform(selected.begin(), selected.end(), selected.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                            notificationsOpen = false;
                            if (selected.find("actualización inminente") != std::string::npos || selected.find("actualización disponible") != std::string::npos ||
                                selected.find("actualizacion disponible") != std::string::npos) {
                                if (updateCheckStatus == 3) {
                                    shopView.open(assetsRoot, cfg.romsRoot, true); state=ScreenState::Shop;
                                } else {
                                    settings.buildCategories(cfg, audio, cfg.romsRoot);
                                    settings.openCategory("software");
                                    settings.anim.open();
                                    state = ScreenState::Settings;
                                }
                            } else if (selected.find("portmaster") != std::string::npos ||
                                       selected.find("ports nuevos") != std::string::npos ||
                                       selected.find("catálogo oficial") != std::string::npos ||
                                       selected.find("catalogo oficial") != std::string::npos) {
                                settings.buildCategories(cfg, audio, cfg.romsRoot);
                                settings.openCategory("portmaster");
                                settings.anim.open();
                                state = ScreenState::Settings;
                            } else {
                                showToast(notifications[selectedNotification]);
                                notificationsOpen = true;
                            }
                        }
                    } else if (act == NavAction::B || act == NavAction::NotificationTap) {
                        notificationsOpen = false;
                        audio.play("back");
                    }
                    continue;
                }
                if (act == NavAction::NotificationTap) {
                    notificationsOpen = true;
                    selectedNotification = 0;
                    audio.play("select");
                    continue;
                }
                if (act == NavAction::X) {
                    controlCenterOpen = true;
                    controlCenterFocus = 0;
                    audio.play("select");
                    continue;
                }
                if (act == NavAction::Y) {
                    notificationsOpen = true;
                    selectedNotification = 0;
                    audio.play("select");
                    continue;
                }
                if (customizePickerOpen) {
                    if (act == NavAction::Left || act == NavAction::Right || act == NavAction::Up || act == NavAction::Down) {
                        customizePickerChoice = 1 - customizePickerChoice;
                        audio.play("move");
                    } else if (act == NavAction::B) {
                        customizePickerOpen = false;
                        audio.play("back");
                    } else if (act == NavAction::A) {
                        customizePickerOpen = false;
                        audio.play("select");
                        if (customizePickerChoice == 0) filesView.openAppIcon(cfg.romsRoot);
                        else filesView.openAppBackground(cfg.romsRoot);
                        state = ScreenState::Files;
                    }
                    continue;
                }
                switch (act) {
                    case NavAction::Left:
                        if (home.filterFocus >= 0) {
                            home.filterFocus = (home.filterFocus + 2) % 3;
                            home.libraryFilterIdx = home.filterFocus;
                            home.selectedIdx = 0;
                            home.scrollX.snap(0.0f);
                        } else if (home.dockIdx != -1) {
                            home.dockIdx = (home.dockIdx - 1 + 5) % 5;
                        } else if (!home.profileFocus) {
                            if (count > 0) { home.selectedIdx = (home.selectedIdx - 1 + count) % count; home.hintCarouselStep(-1); }
                            home.ensureVisible(home.selectedIdx, count);
                        }
                        audio.play("move");
                        break;
                    case NavAction::Right:
                        if (home.filterFocus >= 0) {
                            home.filterFocus = (home.filterFocus + 1) % 3;
                            home.libraryFilterIdx = home.filterFocus;
                            home.selectedIdx = 0;
                            home.scrollX.snap(0.0f);
                        } else if (home.dockIdx != -1) {
                            home.dockIdx = (home.dockIdx + 1) % 5;
                        } else if (home.profileFocus) {
                            home.profileFocus = 0;
                        } else {
                            if (count > 0) { home.selectedIdx = (home.selectedIdx + 1) % count; home.hintCarouselStep(1); }
                            home.ensureVisible(home.selectedIdx, count);
                        }
                        audio.play("move");
                        break;
                    case NavAction::Down:
                        if (cfg.homeLayout == 1 && home.filter == HomeFilter::Home && count > 0 && home.dockIdx == -1) { home.selectedIdx = std::min(count - 1, home.selectedIdx + 3); home.ensureVisible(home.selectedIdx, count); audio.play("move"); break; }
                        if (home.profileFocus) {
                            home.profileFocus = 0;
                        } else if (home.dockIdx == -1 && home.filterFocus >= 0) {
                            home.filterFocus = -1;
                            home.dockIdx = 0;
                        } else if (home.dockIdx == -1) {
                            home.filterFocus = home.libraryFilterIdx;
                        }
                        audio.play("move");
                        break;
                    case NavAction::Up:
                        if (cfg.homeLayout == 1 && home.filter == HomeFilter::Home && count > 0 && home.dockIdx == -1) { home.selectedIdx = std::max(0, home.selectedIdx - 3); home.ensureVisible(home.selectedIdx, count); audio.play("move"); break; }
                        if (home.filterFocus >= 0) {
                            home.filterFocus = -1;
                            home.dockIdx = -1;
                        } else if (home.dockIdx != -1) {
                            home.dockIdx = -1;
                            home.filterFocus = home.libraryFilterIdx;
                        } else {
                            home.profileFocus = 1;
                        }
                        audio.play("move");
                        break;
                    case NavAction::L1:
                    case NavAction::R1:
                        if (home.editMode) {
                            cfg.iconSize = (cfg.iconSize + (act == NavAction::R1 ? 1 : 2)) % 3;
                            home.iconSizeMode = cfg.iconSize;
                            home.scrollX.snap(0.0f);
                            persistNow();
                        } else {
                            int tab = static_cast<int>(home.filter);
                            tab = (tab + (act == NavAction::R1 ? 1 : 2)) % 3;
                            home.filter = static_cast<HomeFilter>(tab);
                            home.libraryFilterIdx = 0;
                            home.filterFocus = -1;
                            home.selectedIdx = 0;
                            home.scrollX.snap(0.0f);
                        }
                        audio.play("move");
                        break;
                    case NavAction::Select:
                        audio.play("select");
                        settings.buildCategories(cfg, audio, cfg.romsRoot);
                        settings.anim.open();
                        state = ScreenState::Settings;
                        break;
                    case NavAction::Y:
                        notificationsOpen = true;
                        selectedNotification = 0;
                        audio.play("select");
                        break;
                    case NavAction::Start:
                        audio.play("select");
                        appsDrawerIdx = 0;
                        subPopupIsDrawer = true;
                        home.drawerScrollY.snap(0.0f);
                        home.ensureDrawerVisible(appsDrawerIdx, static_cast<int>(drawerItems.size()), 1);
                        subPopup.open();
                        state = ScreenState::AppsDrawer;
                        break;
                    case NavAction::SearchCombo:
                        audio.play("select");
                        keyboard.open("Buscar juegos, ports y sistemas", home.searchQuery, false,
                            [&](const std::string& query) {
                                home.searchQuery = query;
                                home.filter = HomeFilter::Home;
                                home.libraryFilterIdx = 0;
                                home.selectedIdx = 0;
                                home.dockIdx = -1;
                                home.profileFocus = 0;
                                state = ScreenState::Home;
                            },
                            nullptr);
                        break;
                    case NavAction::CreateFolderCombo:
                        audio.play("select");
                        keyboard.open("New Folder Name (FN+Y)", "", false,
                            [&](const std::string& name) {
                                if (!name.empty()) {
                                    cfg.folders.push_back({name, {}});
                                    activeFolderIdx = static_cast<int>(cfg.folders.size()) - 1;
                                    pickerCursor = 0;
                                    persistNow();
                                    rebuildItems();
                                    state = ScreenState::FolderPicker;
                                }
                            },
                            nullptr);
                        break;
                    case NavAction::UninstallTrigger:
                        if (home.dockIdx == -1 && !home.profileFocus && home.selectedIdx < count) {
                            const auto& victim = visible[home.selectedIdx];
                            if (victim.kind == ItemKind::PortGame && !victim.launchCmd.empty()) {
                                std::error_code ec;
                                fs::remove(victim.launchCmd, ec);
                                cfg.recentIds.erase(std::remove(cfg.recentIds.begin(), cfg.recentIds.end(), victim.id), cfg.recentIds.end());
                                cfg.pinnedIds.erase(std::remove(cfg.pinnedIds.begin(), cfg.pinnedIds.end(), victim.id), cfg.pinnedIds.end());
                                persistNow();
                                rebuildItems();
                                showToast("Uninstalled: " + victim.title);
                                audio.play("back");
                            }
                        }
                        break;
                    case NavAction::A:
                        if (home.filterFocus >= 0) {
                            home.filterFocus = -1;
                            home.dockIdx = -1;
                            audio.play("select");
                        } else if (home.profileFocus) {
                            audio.play("select");
                            home.dockIdx = -1;
                            usersList = scanUsers(usersDir);
                            if (usersList.empty()) usersList.push_back("m");
                            userAvatarPaths = scanUserAvatars(usersDir, usersList);
                            lockView.selectedProfile = 0;
                            lockView.profileAnim.open();
                            state = ScreenState::ProfileSelect;
                        } else if (home.dockIdx != -1) {
                            const int dock = home.dockIdx;
                            home.dockIdx = -1;
                            audio.play("select");
                            if (dock == 0) {
                                usersList = scanUsers(usersDir);
                                if (usersList.empty()) usersList.push_back("m");
                                userAvatarPaths = scanUserAvatars(usersDir, usersList);
                                lockView.selectedProfile = 0; lockView.profileAnim.open();
                                state = ScreenState::ProfileSelect;
                            } else if (dock == 1) {
                                shopView.open(assetsRoot, cfg.romsRoot); state = ScreenState::Shop;
                            } else if (dock == 2) openMusicPlayer();
                            else if (dock == 3) {
                                settings.buildCategories(cfg,audio,cfg.romsRoot); settings.openCategory("controllers");
                                settings.anim.open(); state = ScreenState::Settings;
                            } else if (dock == 4) {
                                settings.buildCategories(cfg,audio,cfg.romsRoot); settings.anim.open(); state = ScreenState::Settings;
                            }
                        } else if (home.editMode && home.dockIdx == -1 && home.selectedIdx < count) {
                            if (home.grabIdx == -1) {
                                home.grabIdx = home.selectedIdx;
                                showToast("Move & press A to swap");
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
                        } else if (home.dockIdx == -1 && home.selectedIdx < count) {
                            const auto& chosen = visible[home.selectedIdx];
                            if (chosen.id == "apps_drawer") {
                                audio.play("select");
                                appsDrawerIdx = 0;
                                subPopupIsDrawer = true;
                                home.drawerScrollY.snap(0.0f);
                                home.ensureDrawerVisible(appsDrawerIdx, static_cast<int>(drawerItems.size()), 1);
                                subPopup.open();
                                state = ScreenState::AppsDrawer;
                            } else if (chosen.id == "drawer_shop") {
                                shopView.open(assetsRoot, cfg.romsRoot);
                                state = ScreenState::Shop;
                            } else if (chosen.id == "drawer_music") {
                                openMusicPlayer();
                            } else if (chosen.kind == ItemKind::UserFolder) {
                                audio.play("select");
                                int fIdx = std::stoi(chosen.id.substr(7));
                                if (fIdx >= 0 && fIdx < (int)cfg.folders.size()) {
                                    activeFolderIdx = fIdx;
                                    currentFolderTitle = cfg.folders[fIdx].name;
                                    currentFolderItems.clear();
                                    for (const auto& fid : cfg.folders[fIdx].itemIds) {
                                        for (const auto& it : allItems) {
                                            if (it.id == fid) { currentFolderItems.push_back(it); break; }
                                        }
                                    }
                                    home.selectedIdx = 0;
                                    home.scrollX.snap(0.0f);
                                    subPopup.open();
                                    state = ScreenState::FolderGames;
                                }
                            } else if (chosen.kind == ItemKind::PortsHub) {
                                if (!chosen.launchCmd.empty()) {
                                    requestGameLaunch(chosen, false, ScreenState::Home);
                                } else {
                                    audio.play("select");
                                    home.filter = HomeFilter::Home;
                                    home.selectedIdx = 0;
                                    home.scrollX.snap(0.0f);
                                }
                            } else if (chosen.kind == ItemKind::EmulatorSystem) {
                                audio.play("select");
                                currentEmuTitle = chosen.title;
                                currentEmuBackground = chosen.bgPath;
                                currentEmuIcon = chosen.iconPath;
                                currentRoms = EmulatorManager::scanSystemRoms(cfg.romsRoot, chosen.systemId, assetsRoot, cfg.preferences);
                                home.selectedIdx = 0;
                                home.scrollX.snap(0.0f);
                                subPopup.open();
                                state = ScreenState::EmulatorGames;
                            } else if (!chosen.launchCmd.empty()) {
                                requestGameLaunch(chosen, chosen.id.rfind("rom_", 0) == 0, ScreenState::Home);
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
                        } else if (home.profileFocus) {
                            home.profileFocus = 0;
                            audio.play("back");
                        } else {
                            settings.buildCategories(cfg, audio, cfg.romsRoot);
                            settings.anim.open();
                            state = ScreenState::Settings;
                            audio.play("select");
                        }
                        break;
                    default: break;
                }
            }
        }

        if (hudTimer > 0.0f) hudTimer = std::max(0.0f, hudTimer - dt);
        if (toastTimer > 0.0f) toastTimer = std::max(0.0f, toastTimer - dt);
        lockView.updateOobe(dt);
        lockView.anim.update(dt);
        lockView.updateProfile(dt);
        if (state == ScreenState::Home && cfg.screenSaverMinutes > 0 &&
            inactivitySeconds >= cfg.screenSaverMinutes * 60.0f) {
            inactivitySeconds = 0.0f;
            audio.pauseBgm();
            SystemBackend::setBrightness(0);
            TextTextureCache::clear();
            texCache.clear();
            state = ScreenState::ScreenAsleep;
        }
        hudFill.update(dt);
        hudVisibility += ((hudTimer > 0.0f ? 1.0f : 0.0f) - hudVisibility) * (1.0f-std::exp(-18.0f*dt));

        auto watchRunningGameSession = [&](bool isResume) {
            bool keepMusic = (cfg.bgmInGames && audio.isBgmEnabled() && !audio.isPaused);
            int curTrk = audio.currentTrackIdx;
            if (isResume) {
                input.shutdown();
                audio.shutdown();
                SDL_HideWindow(window);
#ifdef __linux__
                SessionManager::setDrmMaster(false);
#endif
                if (keepMusic) audio.startExternalBgMusic();
            }

#ifdef __linux__
            if (isResume && suspendedPid > 0) {
                SessionManager::logEvent(cfg.romsRoot, "RESUME", "Resuming title=\"" + suspendedTitle + "\" session=" + std::to_string(suspendedPid));
                if (!SessionManager::resumeSession(suspendedPid)) {
                    SessionManager::logEvent(cfg.romsRoot, "ERROR", "Failed to resume session=" + std::to_string(suspendedPid));
                    audio.stopExternalBgMusic();
                    SessionManager::setDrmMaster(true);
                    if (!restoreDisplayAfterExternalApp()) restoreDisplayAfterExternalApp();
                    SystemBackend::setBrightness(std::max(10, cfg.brightness));
                    audio.currentTrackIdx = curTrk;
                    audio.bgmInGames = cfg.bgmInGames;
                    audio.init(assetsRoot, cfg.romsRoot);
                    audio.setMasterVolume(cfg.systemVolume);
                    audio.setBgmEnabled(cfg.bgmEnabled);
                    audio.setSfxEnabled(cfg.uiSoundsEnabled);
                    audio.resumeBgm();
                    SystemBackend::setPowerSaver(cfg.powerSaver);
                    input.init();
                    input.swapAB = cfg.swapAB;
                    input.resetStartSelectChord();
                    SDL_FlushEvents(SDL_FIRSTEVENT, SDL_LASTEVENT);
                    lastTick = SDL_GetPerformanceCounter();
                    showToast("No se pudo reanudar el juego; puedes cerrarlo");
                    queuedLaunchItem = AppItem{};
                    lockView.suspendBtnIdx = 0;
                    state = ScreenState::SuspendPrompt;
                    return;
                }
            }
            if (suspendedPid > 0) {
                const pid_t gameGroup = suspendedPid;
                InputManager supInput;
                supInput.init();
                supInput.resetStartSelectChord();
                bool suspendedNow = false;
                bool suspendFailed = false;
                bool selfExited = false;
                bool leaderExited = false;
                SDL_Surface* capSurf = nullptr;
                std::string capPath;
                const Uint32 gameStartedAt = SDL_GetTicks();
                bool gamePowerProfileApplied = isResume;
                int sessionCheckCounter = 0;
                Uint32 fnSuspendPressedAt = 0;

                while (true) {
                    std::vector<NavAction> sa;
                    bool sq = false;
                    supInput.poll(0.008f, sa, sq);

                    // Give FN+START a short chord window, then pause on the
                    // FN hold itself instead of waiting for key-up. This stops
                    // ports that treat FN release as their own exit shortcut.
                    if (supInput.fnPressedThisPoll && !supInput.startHeld)
                        fnSuspendPressedAt = SDL_GetTicks();

                    const bool powerPressed = std::find(sa.begin(), sa.end(), NavAction::PowerTap) != sa.end();
                    if (powerPressed) {
                        capSurf = SessionManager::captureFramebufferSurface(gameGroup, capPath);
                        if (SessionManager::suspendSession(gameGroup)) {
                            gameScreenOff = true; suspendedNow = true; break;
                        }
                        if (capSurf) { SDL_FreeSurface(capSurf); capSurf = nullptr; }
                        showToast("No se pudo suspender el juego con Power");
                    }
                    if (supInput.pollForceCloseTrigger()) {
                        fnSuspendPressedAt = 0;
                        SessionManager::logEvent(cfg.romsRoot, "FORCE_CLOSE", "FN+START pressed; terminating title=\"" + suspendedTitle + "\" session=" + std::to_string(gameGroup));
                        bool terminated = SessionManager::terminateSession(gameGroup);
                        if (terminated) {
                            selfExited = true;
                            break;
                        }
                        SessionManager::logEvent(cfg.romsRoot, "ERROR", "FN+START failed to terminate session=" + std::to_string(gameGroup));
                        suspendFailed = true;
                        break;
                    } else if (supInput.pollSuspendTrigger() ||
                               (fnSuspendPressedAt != 0 && supInput.fnHeld && !supInput.startHeld &&
                                static_cast<Uint32>(SDL_GetTicks() - fnSuspendPressedAt) >= 180)) {
                        fnSuspendPressedAt = 0;
                        capSurf = SessionManager::captureFramebufferSurface(gameGroup, capPath);
                        if (SessionManager::suspendSession(gameGroup)) {
                            SessionManager::logEvent(cfg.romsRoot, "SUSPEND", "Suspended title=\"" + suspendedTitle + "\" session=" + std::to_string(gameGroup) + " captured=" + (capSurf ? "yes" : "no"));
                            suspendedNow = true;
                            break;
                        }
                        if (capSurf) { SDL_FreeSurface(capSurf); capSurf = nullptr; }
                        if (!capPath.empty()) { std::error_code ec; fs::remove(capPath, ec); capPath.clear(); }
                        if (!SessionManager::isSessionAlive(gameGroup)) {
                            SessionManager::logEvent(cfg.romsRoot, "EXIT_SELF", "Game exited during suspend attempt session=" + std::to_string(gameGroup));
                            selfExited = true;
                            break;
                        }
                        SessionManager::logEvent(cfg.romsRoot, "ERROR", "Failed to suspend session=" + std::to_string(gameGroup));
                        suspendFailed = true;
                        break;
                    }

                    // dArkOS launch scripts set performance mode on start.
                    // Reapply the user's battery choice after game startup.
                    if (cfg.powerSaver && !gamePowerProfileApplied &&
                        static_cast<Uint32>(SDL_GetTicks() - gameStartedAt) >= 1800) {
                        SystemBackend::setPowerSaver(true);
                        gamePowerProfileApplied = true;
                    }

                    if (!leaderExited) {
                        int st = 0;
                        pid_t res = waitpid(gameGroup, &st, WNOHANG);
                        if (res == gameGroup || (res < 0 && errno != EINTR && errno != ECHILD))
                            leaderExited = true;
                        else if (res < 0 && errno == ECHILD)
                            leaderExited = true;
                    }
                    // Normal monitoring only needs the process/session tree.
                    // Tagged-environment discovery reads /proc/*/environ for
                    // every process and is reserved for suspend/close actions;
                    // doing it 12 times per second competes with port rendering.
                    if (++sessionCheckCounter >= 30) {
                        sessionCheckCounter = 0;
                        if (!SessionManager::isSessionAlive(gameGroup)) {
                            SessionManager::logEvent(cfg.romsRoot, "EXIT_SELF", "Game exited normally title=\"" + suspendedTitle + "\" session=" + std::to_string(gameGroup));
                            selfExited = true;
                            break;
                        }
                    }
                    usleep(8000);
                }
                supInput.shutdown();
                audio.stopExternalBgMusic();
                if (!SessionManager::setDrmMaster(true)) {
                    SessionManager::logEvent(cfg.romsRoot, "WARN", "DRM master still held by child session=" + std::to_string(gameGroup));
                }
                if (!restoreDisplayAfterExternalApp()) {
                    SessionManager::logEvent(cfg.romsRoot, "ERROR", "Display recreation failed after child session=" + std::to_string(gameGroup));
                    SDL_Delay(120);
                    restoreDisplayAfterExternalApp();
                }
                if (capSurf) {
                    if (suspendedFrameTex) SDL_DestroyTexture(suspendedFrameTex);
                    suspendedFrameTex = SDL_CreateTextureFromSurface(renderer, capSurf);
                    SDL_FreeSurface(capSurf);
                    capSurf = nullptr;
                    if (!suspendedFramePath.empty() && suspendedFramePath != capPath) {
                        std::error_code ec;
                        fs::remove(suspendedFramePath, ec);
                    }
                    suspendedFramePath = capPath;
                }
                SystemBackend::setBrightness(std::max(10, cfg.brightness));
                powerFadeAlpha = 0.0f;
                wakeFadeAlpha = 0.0f;
                unlockFade = 0.0f;

                // Keep ALSA untouched while a game session is SIGSTOP'd so we never contend for /dev/snd/*
                if (!suspendedNow && !suspendFailed) {
                    audio.currentTrackIdx = curTrk;
                    audio.bgmInGames = cfg.bgmInGames;
                    audio.init(assetsRoot, cfg.romsRoot);
                    audio.setMasterVolume(cfg.systemVolume);
                    audio.setBgmEnabled(cfg.bgmEnabled);
                    audio.setSfxEnabled(cfg.uiSoundsEnabled);
                    audio.resumeBgm();
                }
                SystemBackend::setPowerSaver(cfg.powerSaver);
                input.init();
                input.swapAB = cfg.swapAB;
                input.resetStartSelectChord();
                SDL_FlushEvents(SDL_FIRSTEVENT, SDL_LASTEVENT);
                lastTick = SDL_GetPerformanceCounter();

                if (suspendedNow && gameScreenOff) {
                    gameScreenOff = false;
                    audio.pauseBgm();
                    SystemBackend::setBrightness(0);
                    state = ScreenState::ScreenAsleep;
                } else if (suspendedNow) {
                    enterLockscreen();
                } else if (suspendFailed) {
                    showToast("No se pudo suspender el juego; puedes cerrarlo aquí");
                    queuedLaunchItem = AppItem{};
                    lockView.suspendBtnIdx = 0;
                    state = ScreenState::SuspendPrompt;
                } else {
                    (void)selfExited;
                    const bool refreshLibraryAfterExit = suspendedId == "ports_hub" || suspendedId == "portmaster";
                    clearSuspendedState();
                    if (refreshLibraryAfterExit) rebuildItems();
                    returnTargetState = ScreenState::Home;
                    tintFadeAlpha = 1.0f;
                    state = ScreenState::ReturningFadeIn;
                    if (isResume) showToast("El juego se cerró al reanudarlo");
                }
            }
#else
            (void)isResume;
            audio.stopExternalBgMusic();
            SDL_ShowWindow(window);
            SDL_RaiseWindow(window);
            audio.currentTrackIdx = curTrk;
            audio.bgmInGames = cfg.bgmInGames;
            audio.init(assetsRoot, cfg.romsRoot);
            audio.setMasterVolume(cfg.systemVolume);
            audio.setBgmEnabled(cfg.bgmEnabled);
            audio.setSfxEnabled(cfg.uiSoundsEnabled);
            audio.resumeBgm();
            SystemBackend::setPowerSaver(cfg.powerSaver);
            input.init();
            input.swapAB = cfg.swapAB;
            input.resetStartSelectChord();
            SDL_FlushEvents(SDL_FIRSTEVENT, SDL_LASTEVENT);
            lastTick = SDL_GetPerformanceCounter();
            tintFadeAlpha = 1.0f;
            state = ScreenState::ReturningFadeIn;
#endif
        };

        if (state == ScreenState::BootIntro) {
            bootTimer += dt;
            if (bootTimer >= 3.4f) {
                audio.startBgm();
                if (isFirstBoot) {
                    lockView.setOobeStep(0);
                    state = ScreenState::Oobe;
                } else {
                    usersList = scanUsers(usersDir);
                    if (usersList.empty()) usersList.push_back("m");
                    userAvatarPaths = scanUserAvatars(usersDir, usersList);
                    lockView.selectedProfile = 0;
                    lockView.profileAnim.open();
                    state = ScreenState::ProfileSelect;
                }
            }
        } else if (state == ScreenState::LaunchingFadeOut) {
            tintFadeAlpha = clamp01(tintFadeAlpha + dt * 3.6f);
            if (tintFadeAlpha >= 1.0f) {
#ifdef __linux__
                const bool keepMusic = (cfg.bgmInGames && audio.isBgmEnabled() && !audio.isPaused);
                const int curTrk = audio.currentTrackIdx;
                input.shutdown();
                audio.shutdown();
                SDL_HideWindow(window);
                SessionManager::setDrmMaster(false);
                if (keepMusic) audio.startExternalBgMusic();
                {
                    pid_t pid = fork();
                    if (pid == 0) {
                        // Isolate the game and all its launch-script children so suspend/exit
                        // controls manage the whole session without restarting Madora.
                        if (setsid() < 0) _exit(126);
                        if (!std::getenv("HOME") || !*std::getenv("HOME")) setenv("HOME", "/home/ark", 1);
                        if (!std::getenv("XDG_DATA_HOME") || !*std::getenv("XDG_DATA_HOME")) {
                            std::string xdg = std::string(std::getenv("HOME")) + "/.local/share";
                            setenv("XDG_DATA_HOME", xdg.c_str(), 1);
                        }
                        if (!std::getenv("CUR_TTY") || !*std::getenv("CUR_TTY")) setenv("CUR_TTY", "/dev/tty0", 1);
                        if (pendingIsRom) {
                            execl("/bin/sh", "sh", "-c", pendingLaunchCmd.c_str(), nullptr);
                        } else {
                            const fs::path script = fs::absolute(pendingLaunchCmd).lexically_normal();
                            if (!cfg.portsDirectory.empty()) setenv("PORTS_DIR", cfg.portsDirectory.c_str(), 1);
                            setenv("PORTMASTER_DIR", cfg.portsDirectory.c_str(), 1);
                            std::error_code cwdError;
                            fs::current_path(script.parent_path(), cwdError);
                            execl("/bin/bash", "bash", script.c_str(), nullptr);
                        }
                        _exit(127);
                    } else if (pid > 0) {
                        suspendedPid = pid;
                        suspendedId = pendingLaunchId;
                        suspendedTitle = pendingLaunchTitle;
                        SessionManager::logEvent(cfg.romsRoot, "START", "Launched title=\"" + suspendedTitle + "\" id=\"" + suspendedId + "\" session=" + std::to_string(pid));
                    } else {
                        SessionManager::logEvent(cfg.romsRoot, "ERROR", "fork() failed for title=\"" + pendingLaunchTitle + "\"");
                        audio.stopExternalBgMusic();
                        SessionManager::setDrmMaster(true);
                        if (!restoreDisplayAfterExternalApp()) restoreDisplayAfterExternalApp();
                        audio.currentTrackIdx = curTrk;
                        audio.bgmInGames = cfg.bgmInGames;
                        audio.init(assetsRoot, cfg.romsRoot);
                        audio.setMasterVolume(cfg.systemVolume);
                        audio.setBgmEnabled(cfg.bgmEnabled);
                        audio.setSfxEnabled(cfg.uiSoundsEnabled);
                        audio.resumeBgm();
                        input.init();
                        input.swapAB = cfg.swapAB;
                        showToast("No se pudo iniciar el juego");
                        pendingLaunchCmd.clear();
                        state = returnTargetState;
                    }
                }
                if (suspendedPid > 0) {
                    pendingLaunchCmd.clear();
                    watchRunningGameSession(false);
                }
#else
                if (pendingIsRom) EmulatorManager::launchRom(pendingLaunchCmd);
                else PortManager::launchPort(pendingLaunchCmd);
                pendingLaunchCmd.clear();
                tintFadeAlpha = 1.0f;
                state = ScreenState::ReturningFadeIn;
#endif
            }
        } else if (state == ScreenState::ResumingFadeOut) {
            tintFadeAlpha = clamp01(tintFadeAlpha + dt * 5.2f);
            if (tintFadeAlpha >= 1.0f) {
                tintFadeAlpha = 0.0f;
                watchRunningGameSession(true);
            }
        } else if (state == ScreenState::ReturningFadeIn) {
            tintFadeAlpha = clamp01(tintFadeAlpha - dt * 3.6f);
            if (tintFadeAlpha <= 0.0f) {
                if (returnTargetState == ScreenState::Lockscreen) enterLockscreen();
                else state = returnTargetState;
            }
        } else if (state == ScreenState::SystemSuspendFadeOut) {
            powerFadeAlpha = clamp01(powerFadeAlpha + dt * 2.5f);
            if (powerFadeAlpha >= 1.0f) {
                const bool didSuspendSystem = SystemBackend::suspendSystem();
                const bool displayReady = restoreUiAfterSystemResume(didSuspendSystem);
                powerFadeAlpha = 0.0f;
                settings.anim.close();
                enterLockscreen();
                wakeFadeAlpha = 1.0f;
                if (!didSuspendSystem) showToast("El sistema no pudo entrar en reposo");
                if (!displayReady) showToast("La pantalla está volviendo a iniciar; espera un momento");
            }
        } else if (state == ScreenState::ScreenSleepFadeOut) {
            powerFadeAlpha = clamp01(powerFadeAlpha + dt * 2.8f);
            if (powerFadeAlpha >= 1.0f) {
                powerFadeAlpha = 0.0f;
                SystemBackend::setBrightness(0);
                state = ScreenState::ScreenAsleep;
            }
        } else if (state == ScreenState::PowerOffFadeOut || state == ScreenState::RebootFadeOut) {
            powerFadeAlpha = clamp01(powerFadeAlpha + dt * 2.5f);
            if (powerFadeAlpha >= 1.0f) {
                running = false;
                if (state == ScreenState::RebootFadeOut) SystemBackend::rebootSystem();
                else SystemBackend::shutdownSystem();
            }
        }

        auto visibleHome = home.filteredItems(allItems, cfg.pinnedIds, cfg.recentIds);
        lockFnTapWindow = std::max(0.0f, lockFnTapWindow - dt);
        unlockFade = std::max(0.0f, unlockFade - dt * 4.2f);
        wakeFadeAlpha = std::max(0.0f, wakeFadeAlpha - dt * 2.8f);
        const auto& activeList = (state == ScreenState::EmulatorGames)
            ? currentRoms
            : (state == ScreenState::FolderGames ? currentFolderItems : visibleHome);
        home.update(dt, static_cast<int>(activeList.size()), activeList);
        const ScraperProgress scraperProgress = scraperWorker.progress();
        settings.scraperRunning = scraperProgress.running;
        settings.scraperProgressPercent = scraperProgress.total > 0
            ? scraperProgress.completed * 100 / scraperProgress.total : 0;
        settings.scraperProgressText = scraperProgress.paused ? "Pausado · " + scraperProgress.message :
            (scraperProgress.cancelled && scraperProgress.running ? "Cancelando…" : scraperProgress.message);
        if (scraperProgress.running && scraperProgress.total > 0)
            settings.scraperProgressText += " " + std::to_string(scraperProgress.completed) + "/" + std::to_string(scraperProgress.total);
        home.scraperRunning = scraperProgress.running;
        home.scraperProgressPercent = settings.scraperProgressPercent;
        subPopup.update(dt);
        settings.anim.update(dt);
        if (state == ScreenState::Settings && !settings.anim.active) {
            persistNow();
            state = ScreenState::Home;
        }
        settings.updateMotion(dt);
        filesView.anim.update(dt);
        musicView.anim.update(dt);
        keyboard.anim.update(dt);

        // Render
        if (state == ScreenState::BootIntro) {
            SDL_SetRenderDrawColor(renderer, 14, 18, 26, 255);
            SDL_RenderClear(renderer);
            const float fadeOut = 1.0f - clamp01((bootTimer - 3.0f) / 0.4f);
            const float fadeIn = easeOutCubic(clamp01(bootTimer / 0.62f));
            const float pulse = 1.0f - clamp01(std::fmod(std::max(0.0f, bootTimer) * 0.50f, 1.0f));
            for (int wave = 0; wave < 3; ++wave) {
                const float phase = std::fmod(pulse + wave * 0.34f, 1.0f);
                const int size = 120 + static_cast<int>(phase * 270.0f);
                const float waveAlpha = fadeIn * fadeOut * (1.0f - phase) * 0.16f;
                MadoraDesignEngine::drawOutline(renderer, (640 - size) / 2, (480 - size) / 2,
                    size, size, size / 2, theme.focusBorder, waveAlpha);
            }
            // The word itself is the Madora logo. Reveal it across the line
            // with a restrained moving glint; no symbol or raster logo.
            const std::string wordmark = "madora";
            int wordW = 0, wordH = 0;
            if (fontLg) TTF_SizeUTF8(fontLg, wordmark.c_str(), &wordW, &wordH);
            const int wordX = 320 - wordW / 2;
            const int wordY = 218;
            const float reveal = easeOutCubic(clamp01((bootTimer - 0.45f) / 1.12f));
            SDL_Rect wordClip{wordX, wordY - wordH / 2 - 4,
                              std::max(1, static_cast<int>(wordW * reveal)), wordH + 8};
            SDL_RenderSetClipRect(renderer, &wordClip);
            drawText(renderer, fontLg, wordmark, 320, wordY, {239, 243, 252, 255}, true, true, fadeIn * fadeOut);
            SDL_RenderSetClipRect(renderer, nullptr);
            if (reveal > 0.02f && reveal < 0.99f) {
                const int glintX = wordX + static_cast<int>(wordW * reveal);
                fillRoundedRect(renderer, glintX - 2, wordY - 3, 4, wordH + 6, 2,
                                {255,255,255,255}, fadeIn * fadeOut * 0.72f);
            }
            drawText(renderer, fontMd, "1.0 AERO RAY · ALPHA", 320, 278,
                     {164, 184, 222, 255}, true, true, fadeIn * fadeOut);
            fillRoundedRect(renderer, 176, 318, 288, 5, 3, {255,255,255,255}, fadeIn * fadeOut * 0.14f);
            fillRoundedRect(renderer, 176, 318, static_cast<int>(288 * clamp01(bootTimer / 3.0f)), 5, 3,
                            theme.focusBorder, fadeIn * fadeOut * 0.88f);
        } else if (state == ScreenState::ScreenAsleep) {
            SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
            SDL_RenderClear(renderer);
        } else if (state == ScreenState::Oobe) {
            std::string oobeFavoriteTitle;
            std::vector<AppItem> oobeCandidates;
            for (const auto& item : allItems) if (item.kind == ItemKind::RomGame || item.kind == ItemKind::PortGame) oobeCandidates.push_back(item);
            if (!oobeCandidates.empty()) {
                const int idx = lockView.oobeFavoriteCursor % static_cast<int>(oobeCandidates.size());
                oobeFavoriteTitle = oobeCandidates[idx].title;
            }
            lockView.renderOobe(renderer, texCache, fontLg, fontMd, fontSm, iconFont, theme,
                                SystemBackend::getClockString(cfg.clock24h), assetsRoot, cfg.activeUser,
                                cfg.profileAge, oobeFavoriteTitle);
            if (keyboard.anim.active) keyboard.render(renderer, fontMd, fontSm, theme);
        } else if (state == ScreenState::ProfileSelect) {
            lockView.renderProfiles(renderer, texCache, fontLg, fontMd, fontSm, iconFont, theme, usersList, userAvatarPaths,
                                    SystemBackend::getClockString(cfg.clock24h));
            if (keyboard.anim.active) keyboard.render(renderer, fontMd, fontSm, theme);
        } else if (state == ScreenState::Lockscreen || state == ScreenState::ResumingFadeOut) {
            const std::string lockWallpaper = !cfg.lockscreenWallpaperPath.empty() && fs::exists(cfg.lockscreenWallpaperPath)
                ? cfg.lockscreenWallpaperPath : cfg.wallpaperPath;
            SDL_Texture* wpTex = nullptr;
            if (suspendedPid <= 0 && cfg.lockBackgroundStyle == 0 && !lockVideoFrames.empty())
                wpTex = texCache.get(renderer, lockVideoFrames[lockFrameIndex % lockVideoFrames.size()]);
            if (!wpTex && !lockWallpaper.empty()) wpTex = texCache.get(renderer, lockWallpaper);
            std::string nowPlaying;
            if (!audio.tracks.empty() && audio.currentTrackIdx >= 0 && audio.currentTrackIdx < static_cast<int>(audio.tracks.size()) && Mix_PlayingMusic())
                nowPlaying = audio.tracks[audio.currentTrackIdx].title;
            SDL_Texture* pausedTex = suspendedFrameTex
                ? suspendedFrameTex
                : (suspendedPid > 0 && !suspendedFramePath.empty() ? texCache.get(renderer, suspendedFramePath) : nullptr);
            const float overlayAlpha = (state == ScreenState::ResumingFadeOut)
                ? (1.0f - tintFadeAlpha)
                : (lockView.anim.active ? lockView.anim.alpha() : 1.0f);
            lockView.renderLockscreen(renderer, texCache, fontLg, fontMd, fontSm, theme,
                                      lockRecommendations, suspendedPid > 0, cfg.activeUser, cfg.avatarPath,
                                      SystemBackend::getClockString(cfg.clock24h), assetsRoot, nowPlaying,
                                      SystemBackend::getAvailableMemoryMB(), wpTex,
                                      pausedTex, suspendedTitle, overlayAlpha, cfg.lockscreenDistortion,
                                      cfg.lockscreenClockColor, cfg.lockscreenOutlineStyle, cfg.lockscreenContinueScale,
                                      !cfg.pinCode.empty(), notifications, lockUnlockHoldProgress, &cfg);
        } else {
            SDL_Texture* wpTex = cfg.wallpaperPath.empty() ? nullptr : texCache.get(renderer, cfg.wallpaperPath);
            MadoraDesignEngine::drawBackground(renderer, theme, wpTex);
            if (cfg.homeLayout == 0 && (state == ScreenState::Home || state == ScreenState::Settings ||
                (state == ScreenState::ReturningFadeIn && returnTargetState == ScreenState::Home))) {
                home.renderDynamicBackground(renderer, texCache, theme, assetsRoot);
                fillRoundedRect(renderer, 0, 0, 640, 480, 0, theme.bgTop, 0.45f);
            }
            if (state != ScreenState::AppsDrawer) {
                home.render(renderer, texCache, fontLg, fontMd, fontSm, iconFont, theme, allItems, assetsRoot, cfg.pinnedIds, suspendedTitle, cfg.recentIds, cfg.avatarPath, cfg.homeLayout);
            }
            if (state == ScreenState::AppsDrawer || (state == ScreenState::Home && subPopup.active && subPopupIsDrawer)) {
                float a = subPopup.active ? subPopup.alpha() : 1.0f;
                fillRoundedRect(renderer, 0, 0, 640, 480, 0, theme.bgTop, 0.96f * a);
                fillRoundedRect(renderer, 0, 0, 640, 480, 0, theme.bgBottom, 0.16f * a);
                refreshLibraryItems();
                home.renderLibraryGrid(renderer, texCache, fontLg, fontSm, iconFont, theme, libraryItems, appsDrawerIdx, assetsRoot, a);
            }

            if (state == ScreenState::EmulatorGames || state == ScreenState::FolderGames) {
                float a = subPopup.active ? subPopup.alpha() : 1.0f;
                fillRoundedRect(renderer, 0, 0, 640, 480, 0, theme.bgTop, a);
                MadoraDesignEngine::drawBackground(renderer, theme, wpTex);
                if (state == ScreenState::EmulatorGames && !currentEmuBackground.empty()) {
                    SDL_Texture* background = texCache.getBlurred(renderer, currentEmuBackground, 160);
                    if (background) {
                        SDL_SetTextureAlphaMod(background, 195);
                        SDL_Rect dst{-24, 0, 688, 480};
                        SDL_RenderCopy(renderer, background, nullptr, &dst);
                        SDL_SetTextureAlphaMod(background, 255);
                    }
                }
                home.renderDynamicBackground(renderer, texCache, theme, assetsRoot);
                const std::string& hdr = (state == ScreenState::EmulatorGames) ? currentEmuTitle : currentFolderTitle;
                const auto& itemsRef = (state == ScreenState::EmulatorGames) ? currentRoms : currentFolderItems;
                drawText(renderer, fontSm, state == ScreenState::EmulatorGames ? "Emuladores" : "Biblioteca", 16, 76, theme.focusBorder, false, true, a);
                drawText(renderer, fontLg, hdr, 16, 108, theme.textPrimary, false, true, a);
                home.renderHorizontalCarousel(renderer, texCache, fontLg, fontMd, fontSm, iconFont, theme, itemsRef,
                                              motion::CarouselY, state == ScreenState::EmulatorGames ? currentEmuIcon : "");
                if (a < 0.999f)
                    fillRoundedRect(renderer, 0, 0, 640, 480, 0, theme.bgTop, (1.0f - a) * 0.65f);
            }

            if (state == ScreenState::FolderPicker && activeFolderIdx >= 0 && activeFolderIdx < (int)cfg.folders.size()) {
                MadoraDesignEngine::drawBackground(renderer, theme, wpTex);
                drawText(renderer, fontLg, "Folder: " + cfg.folders[activeFolderIdx].name, 32, 58, theme.textPrimary);
                drawText(renderer, fontSm, "A: Toggle Item   B: Done", 420, 66, theme.textMuted);
                MadoraDesignEngine::drawPanel(renderer, 32, 102, 576, 350, 22, false, theme);
                const auto& fIds = cfg.folders[activeFolderIdx].itemIds;
                int start = std::max(0, pickerCursor - 5);
                bool isDark = (theme.bgTop.r < 128);
                SDL_Color selTint = isDark ? SDL_Color{56, 78, 112, 248} : SDL_Color{226, 242, 255, 248};
                for (int i = start; i < (int)allItems.size() && i < start + 6; ++i) {
                    int row = i - start;
                    int iy = 114 + row * 52;
                    if (i == pickerCursor) MadoraDesignEngine::drawPanel(renderer, 44, iy, 552, 44, 14, true, theme, 1.0f, selTint);
                    bool inF = std::find(fIds.begin(), fIds.end(), allItems[i].id) != fIds.end();
                    drawText(renderer, fontMd, (inF ? "[x] " : "[ ] ") + allItems[i].title, 60, iy + 11, theme.textPrimary);
                }
            }

            if (state == ScreenState::Home || state == ScreenState::AppsDrawer ||
                (state == ScreenState::ReturningFadeIn && returnTargetState == ScreenState::Home))
                home.renderTopBar(renderer, texCache, fontLg, fontMd, fontSm, iconFont, theme, assetsRoot,
                                  cfg.activeUser, SystemBackend::getClockString(cfg.clock24h), batteryPct, wifiConnected, cfg.avatarPath, 1.0f, static_cast<int>(notifications.size()));

            if (settings.anim.active) {
                settings.render(renderer, texCache, fontLg, fontMd, fontSm, iconFont, theme, assetsRoot,
                                SystemBackend::getClockString(cfg.clock24h));
            }
            if (bottomSheetProgress > 0.002f && (state == ScreenState::Home || state == ScreenState::Settings)) {
                const float sheetAlpha = std::min(1.0f, bottomSheetProgress);
                fillRoundedRect(renderer, 0, 0, 640, 480, 0, {5, 7, 12, 255}, 0.60f * sheetAlpha);
                const bool control = controlCenterOpen;
                const int ph = control ? 294 : 264;
                const int px = 12, pw = 616;
                const int py = 470 - static_cast<int>(std::lround(ph * bottomSheetProgress));
                MadoraDesignEngine::drawPanel(renderer, px, py, pw, ph, 30, true, theme, sheetAlpha);
                drawText(renderer, fontMd, control ? "Centro de control" : "Notificaciones", px + 20, py + 18, theme.textPrimary);
                drawTextRight(renderer, fontSm, control ? "B Cerrar" : "A Descartar · B Cerrar", px + pw - 20, py + 22, theme.textMuted);
                if (control) {
                    const char* labels[] = {"Wi-Fi", "Noche", "Sonidos", "Ahorro"};
                    const std::string states[] = {
                        cfg.wifiEnabled ? "Activado" : "Desactivado",
                        cfg.nightMode ? "Activado" : "Desactivado",
                        cfg.uiSoundsEnabled ? "Activados" : "Desactivados",
                        cfg.powerSaver ? "Activado" : "Desactivado"
                    };
                    const int gap = 8, cellW = (pw - 36 - gap * 3) / 4;
                    for (int i = 0; i < 4; ++i) {
                        const int bx = px + 18 + i * (cellW + gap), by = py + 52;
                        MadoraDesignEngine::drawPanel(renderer, bx, by, cellW, 86, 22,
                            controlCenterFocus == i, theme, sheetAlpha, controlCenterFocus == i ? theme.focusBorder : theme.cardBg);
                        drawMaterialIcon(renderer, iconFont, i == 0 ? "wifi" : i == 1 ? "dark_mode" : i == 2 ? "volume_up" : "battery_saver",
                                         bx + cellW / 2, by + 24, controlCenterFocus == i ? theme.bgTop : theme.focusBorder, sheetAlpha, 20);
                        drawText(renderer, fontSm, labels[i], bx + cellW / 2, by + 50, theme.textPrimary, true, true, sheetAlpha);
                        drawText(renderer, fontSm, states[i], bx + cellW / 2, by + 70, theme.textMuted, true, true, sheetAlpha);
                    }
                    auto slider = [&](int index, const char* label, int value, int y) {
                        const int x = px + 18, w = pw - 36;
                        MadoraDesignEngine::drawPanel(renderer, x, y, w, 46, 23, controlCenterFocus == index, theme, sheetAlpha,
                            controlCenterFocus == index ? theme.focusBorder : theme.cardBg);
                        const int fillW = std::max(0, std::min(100, value)) * (w - 12) / 100;
                        fillRoundedRect(renderer, x + 6, y + 5, fillW, 36, 18, theme.focusBorder, sheetAlpha * 0.46f);
                        drawText(renderer, fontSm, label, x + 20, y + 15, theme.textPrimary, false, false, sheetAlpha);
                        drawTextRight(renderer, fontSm, std::to_string(value) + "%", x + w - 18, y + 15, theme.textPrimary, sheetAlpha);
                    };
                    slider(4, "Brillo", cfg.brightness, py + 150);
                    slider(5, "Volumen", cfg.systemVolume, py + 204);
                } else if (notifications.empty()) {
                    drawText(renderer, fontMd, "Todo al día", px + pw / 2, py + 126, theme.textMuted, true, true, sheetAlpha);
                } else {
                    const int total = static_cast<int>(notifications.size());
                    selectedNotification = std::max(0, std::min(selectedNotification, total - 1));
                    const int centerX = px + pw / 2 - 125;
                    const SDL_Rect cardsClip{px + 8, py + 52, pw - 16, 158};
                    SDL_RenderSetClipRect(renderer, &cardsClip);
                    for (int index = 0; index < total; ++index) {
                        const bool selected = index == selectedNotification;
                        const int cardX = centerX + index * 262 - static_cast<int>(std::lround(notificationCarouselOffset));
                        if (cardX > px + pw || cardX + 250 < px) continue;
                        const int cardY = py + 56;
                        MadoraDesignEngine::drawPanel(renderer, cardX, cardY, 250, 150, 24,
                            selected, theme, sheetAlpha, selected ? theme.cardBg : theme.bgTop);
                        fillRoundedRect(renderer, cardX + 14, cardY + 14, 38, 38, 13,
                                        selected ? theme.focusBorder : theme.cardBorder, sheetAlpha);
                        drawMaterialIcon(renderer, iconFont, "notifications", cardX + 33, cardY + 33,
                                         selected ? theme.bgTop : theme.textMuted, sheetAlpha, 20);
                        drawTextRight(renderer, fontSm, "ahora", cardX + 232, cardY + 22, theme.textMuted, sheetAlpha);
                        drawTextWrapped(renderer, fontMd, notifications[index], cardX + 16, cardY + 68, 218, 2, theme.textPrimary, sheetAlpha);
                        drawText(renderer, fontSm, "Madora", cardX + 16, cardY + 124, theme.textMuted, false, false, sheetAlpha);
                    }
                    SDL_RenderSetClipRect(renderer, nullptr);
                    const int dotsWidth = total * 10 + std::max(0, total - 1) * 5;
                    for (int i = 0; i < total; ++i) {
                        const int dx = px + (pw - dotsWidth) / 2 + i * 15;
                        fillRoundedRect(renderer, dx, py + 220, i == selectedNotification ? 20 : 10, 7, 4,
                                        i == selectedNotification ? theme.focusBorder : theme.cardBorder, sheetAlpha);
                    }
                }
            }

            if (customizePickerOpen) {
                fillRoundedRect(renderer, 0, 0, 640, 480, 0, theme.tintOverlay, 0.58f);
                MadoraDesignEngine::drawPanel(renderer, 112, 150, 416, 180, 24, true, theme);
                drawText(renderer, fontMd, "Personalizar " + customizeItemTitle, 320, 174, theme.textPrimary, true, true);
                MadoraDesignEngine::drawPanel(renderer, 138, 204, 170, 72, 18, customizePickerChoice == 0, theme);
                MadoraDesignEngine::drawPanel(renderer, 332, 204, 170, 72, 18, customizePickerChoice == 1, theme);
                drawText(renderer, fontSm, "Cambiar icono", 223, 239, theme.textPrimary, true, true);
                drawText(renderer, fontSm, "Cambiar carátula", 417, 239, theme.textPrimary, true, true);
                drawText(renderer, fontSm, "← / → elegir   ·   A abrir archivos   ·   B volver", 320, 304, theme.textMuted, true, true);
            }
            if (filesView.anim.active) {
                filesView.render(renderer, texCache, fontLg, fontMd, fontSm, theme);
            }
            if (state == ScreenState::Shop) shopView.render(renderer, texCache, assetsRoot, fontLg, fontMd, fontSm, theme);
            if (musicView.anim.active) {
                musicView.render(renderer, texCache, fontLg, fontMd, fontSm, iconFont, theme, audio, cfg, assetsRoot);
            }
            if (state == ScreenState::SuspendPrompt) {
                lockView.renderSuspendPrompt(renderer, fontMd, fontSm, theme, suspendedTitle,
                                             SystemBackend::getAvailableMemoryMB(),
                                             !queuedLaunchItem.id.empty() || !queuedLaunchItem.launchCmd.empty());
            }
            if (keyboard.anim.active) {
                keyboard.render(renderer, fontMd, fontSm, theme);
            }

            if (input.uninstallHoldProgress > 0.02f) {
                MadoraDesignEngine::drawPanel(renderer, 170, 354, 300, 44, 22, true, theme);
                drawText(renderer, fontSm, "Hold FN+R2 to uninstall...", 320, 368, theme.textPrimary, true, true);
                fillRoundedRect(renderer, 190, 384, 260, 6, 3, theme.cardBorder);
                fillRoundedRect(renderer, 190, 384, static_cast<int>(260 * input.uninstallHoldProgress), 6, 3, {235, 85, 95, 255});
            }

            if (hudVisibility > 0.01f) {
                const float va = clamp01(hudVisibility);
                if (hudIsVolume) {
                    const int vx = 584 + static_cast<int>((1.0f - va) * 52.0f);
                    MadoraDesignEngine::drawPanel(renderer, vx, 132, 44, 216, 22, true, theme, va);
                    drawMaterialIcon(renderer, iconFont, hudFill.current < 0.02f ? "volume_off" : "volume_up",
                                     vx + 22, 157, theme.textPrimary, va, 20);
                    fillRoundedRect(renderer, vx + 10, 186, 24, 132, 12, theme.cardBorder, va);
                    const int volumeHeight = std::max(0, static_cast<int>(126.0f * hudFill.current));
                    if (volumeHeight > 0)
                        fillRoundedRect(renderer, vx + 10, 318 - volumeHeight, 24, volumeHeight, 12, theme.focusBorder, va);
                    drawText(renderer, fontSm, std::to_string(cfg.systemVolume), vx + 22, 332, theme.textPrimary, true, true, va);
                } else {
                    MadoraDesignEngine::drawPanel(renderer, 196, 14, 248, 38, 19, true, theme, va);
                    drawText(renderer, fontSm, hudLabel, 214, 25, theme.textPrimary, false, false, va);
                    fillRoundedRect(renderer, 298, 29, 128, 8, 4, theme.cardBorder, va);
                    int vw = std::max(4, static_cast<int>(128 * hudFill.current));
                    fillRoundedRect(renderer, 298, 29, vw, 8, 4, theme.focusBorder, va);
                }
            }

            if (toastTimer > 0.0f && !toastMsg.empty()) {
                const float ta = clamp01(std::min((1.8f - toastTimer) * 8.0f, toastTimer * 2.4f));
                const int toastX = 92 + static_cast<int>((1.0f - ta) * 26.0f);
                MadoraDesignEngine::drawPanel(renderer, toastX, 402, 456, 48, 24, true, theme, ta);
                fillRoundedRect(renderer, toastX + 10, 410, 32, 32, 16, theme.focusBorder, ta);
                drawMaterialIcon(renderer, iconFont, "notifications_active", toastX + 26, 426, theme.bgTop, ta, 18);
                drawTextWrapped(renderer, fontSm, toastMsg, toastX + 52, 416, 382, 2, theme.textPrimary, ta);
            }

            if (cfg.showFps && dt > 0.0f) {
                int fps = static_cast<int>(1.0f / dt);
                drawText(renderer, fontSm, std::to_string(fps) + " FPS", 295, 452, theme.textMuted);
            }

            if (state == ScreenState::PowerOffFadeOut || state == ScreenState::RebootFadeOut ||
                state == ScreenState::SystemSuspendFadeOut || state == ScreenState::ScreenSleepFadeOut) {
                const float p = easeOutCubic(powerFadeAlpha);
                // Layered dimming and a moving power indicator.
                fillRoundedRect(renderer, 0, 0, 640, 480, 0, {8, 12, 22, 255}, p);
                if (state == ScreenState::ScreenSleepFadeOut || state == ScreenState::SystemSuspendFadeOut) {
                    const float pulse = clamp01(p * 4.0f) * clamp01((1.0f - p) * 2.0f);
                    if (pulse > 0.01f) {
                        const int size = 58 + static_cast<int>(12.0f * p);
                        MadoraDesignEngine::drawPanel(renderer, 320 - size / 2, 240 - size / 2, size, size,
                                                      size / 2, false, theme, pulse * 0.92f, theme.cardBg);
                        drawMaterialIcon(renderer, iconFont, "power_settings_new", 320, 240,
                                         theme.textPrimary, pulse, 30);
                    }
                }
            }
        }
        if (unlockFade > 0.0f && state != ScreenState::Lockscreen) {
            fillRoundedRect(renderer, 0, 0, 640, 480, 0, {10, 16, 30, 255}, unlockFade);
        }

        if (state == ScreenState::LaunchingFadeOut || state == ScreenState::ReturningFadeIn) {
            const bool entering = (state == ScreenState::LaunchingFadeOut);
            const float raw = entering ? tintFadeAlpha : (1.0f - tintFadeAlpha);
            const float p = easeInOutCubic(clamp01(raw));
            const float veil = entering ? p : (1.0f - p);
            fillRoundedRect(renderer, 0, 0, 640, 480, 0, {10, 14, 24, 255}, veil);

            // A quiet icon handoff gives the fade a visual anchor. The image
            // grows only slightly; two low-alpha echoes act like invisible
            // motion layers instead of a heavy blur or a hard zoom.
            const std::string& iconPath = !transitionItem.coverPath.empty()
                ? transitionItem.coverPath : transitionItem.iconPath;
            SDL_Texture* motionIcon = iconPath.empty() ? nullptr : texCache.getRounded(renderer, iconPath, 0.20f);
            if (motionIcon) {
                const float travel = entering ? p : (1.0f - p);
                const float fx = transitionFromX;
                const float fy = transitionFromY;
                const float size = 96.0f + 8.0f * travel;
                const int side = static_cast<int>(size);
                const Uint8 iconAlpha = static_cast<Uint8>(std::max(0.0f, std::min(255.0f,
                    (entering ? (1.0f - p) : p) * 142.0f)));
                SDL_Rect echo{static_cast<int>(fx - size / 2) + 2,
                              static_cast<int>(fy - size / 2) + 2, side, side};
                SDL_SetTextureAlphaMod(motionIcon, static_cast<Uint8>(iconAlpha * 0.10f));
                SDL_RenderCopy(renderer, motionIcon, nullptr, &echo);
                SDL_Rect image{static_cast<int>(fx - size / 2), static_cast<int>(fy - size / 2), side, side};
                SDL_SetTextureAlphaMod(motionIcon, iconAlpha);
                SDL_RenderCopy(renderer, motionIcon, nullptr, &image);
                SDL_SetTextureAlphaMod(motionIcon, 255);
            }
        }
        if (wakeFadeAlpha > 0.0f)
            fillRoundedRect(renderer, 0, 0, 640, 480, 0, {8, 12, 22, 255}, wakeFadeAlpha);

        // Apply Night Warm Filter & Contrast across every screen!
        MadoraDesignEngine::applyDisplayPostProcess(renderer, cfg.nightMode, cfg.nightIntensity, cfg.contrast);

        SDL_RenderPresent(renderer);
        // Accelerated renderers use VSync. Pace the software fallback at the
        // same 60 Hz target so animation timing and input feel stay consistent.
        if (!rendererVsync) {
            const Uint64 elapsed = SDL_GetPerformanceCounter() - frameStart;
            const Uint64 targetTicks = freq / 60;
            if (elapsed < targetTicks) {
                const Uint64 remaining = targetTicks - elapsed;
                const Uint32 waitMs = static_cast<Uint32>((remaining * 1000) / freq);
                if (waitMs > 0) SDL_Delay(waitMs);
            }
        }
    }

    persistNow();
#ifdef __linux__
    if (hostPid > 0) { kill(hostPid, SIGTERM); waitpid(hostPid, nullptr, 0); }
    if (companionPid > 0) {
        kill(companionPid, SIGTERM);
        waitpid(companionPid, nullptr, 0);
        std::error_code ec;
        fs::remove(cfg.romsRoot + "/madora/companion-session.txt", ec);
    }
    if (suspendedPid > 0) {
        SessionManager::logEvent(cfg.romsRoot, "TERMINATE", "Madora exiting; cleaning suspended session=" + std::to_string(suspendedPid));
        SessionManager::terminateSession(suspendedPid);
    }
#endif
    clearSuspendedState();
    input.shutdown();
    TextTextureCache::clear();
    texCache.clear();
    if (transitionBlurTexture) SDL_DestroyTexture(transitionBlurTexture);
    audio.shutdown();
    if (fontLg) TTF_CloseFont(fontLg);
    if (fontMd) TTF_CloseFont(fontMd);
    if (fontSm) TTF_CloseFont(fontSm);
    if (iconFont) TTF_CloseFont(iconFont);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    TTF_Quit();
    IMG_Quit();
    SDL_Quit();
#ifdef __linux__
    if (restartRequested) {
        execl("/proc/self/exe", "madora-ui", static_cast<char*>(nullptr));
    }
#endif
    return 0;
}
