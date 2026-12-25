#pragma once
#include "Types.hpp"
#include <filesystem>
#include <vector>
#include <algorithm>
#include <fstream>
#include <regex>
#include <sstream>
#include <cctype>
#include <cstring>
#include <unordered_map>
#include <cstdlib>
#ifdef __linux__
#include <unistd.h>
#endif

namespace fs = std::filesystem;

namespace madora {

struct EmulatorDef {
    std::string folder;
    std::string displayName;
    std::string retroarchCore;
    std::vector<std::string> exts;
    std::string displayFolder;
    std::string launchTemplate;
};

class EmulatorManager {
public:
    static std::string findExecutable(const std::vector<std::string>& names) {
#ifdef __linux__
        std::vector<std::string> dirs{"/usr/local/bin", "/usr/bin", "/opt/ppsspp", "/opt/retroarch/bin"};
        if (const char* path = std::getenv("PATH")) {
            std::istringstream stream(path);
            std::string dir;
            while (std::getline(stream, dir, ':')) if (!dir.empty() && dir.front() == '/') dirs.push_back(dir);
        }
        for (const auto& name : names) for (const auto& dir : dirs) {
            const auto path = fs::path(dir) / name;
            std::error_code ec;
            if (fs::is_regular_file(path, ec) && access(path.c_str(), X_OK) == 0) return path.string();
        }
#endif
        return "";
    }
    static std::string findPpssppLauncher() {
        return findExecutable({"PPSSPPSDL", "ppsspp", "PPSSPPQt"});
    }

    static std::vector<std::string> coreDirectories() {
        return {"/home/ark/.config/retroarch/cores", "/home/ark/.config/retroarch/cores32",
                "/opt/retroarch/cores", "/opt/retroarch/cores32", "/usr/lib/libretro",
                "/usr/lib/aarch64-linux-gnu/libretro", "/usr/local/lib/libretro"};
    }
    static std::vector<std::string> installedCores() {
        std::vector<std::string> cores;
        for (const auto& dir : coreDirectories()) {
            std::error_code ec;
            fs::directory_iterator it(dir, fs::directory_options::skip_permission_denied, ec), end;
            for (; !ec && it != end; it.increment(ec)) {
                std::error_code fileError;
                if (it->is_regular_file(fileError) && it->path().extension() == ".so")
                    cores.push_back(it->path().filename().string());
            }
        }
        std::sort(cores.begin(), cores.end());
        cores.erase(std::unique(cores.begin(), cores.end()), cores.end());
        return cores;
    }
    static std::string installedCorePath(const std::string& core) {
        if (core.empty() || fs::path(core).filename() != fs::path(core)) return "";
        for (const auto& dir : coreDirectories()) {
            std::error_code ec;
            const auto path = fs::path(dir) / core;
            if (fs::is_regular_file(path, ec)) return path.string();
        }
        return "";
    }
    static std::string shellQuote(const std::string& value) {
        std::string quoted = "'";
        for (char c : value) {
            if (c == '\'') quoted += "'\\''";
            else quoted += c;
        }
        quoted += "'";
        return quoted;
    }

    static void replaceAll(std::string& value, const std::string& token, const std::string& replacement) {
        size_t pos = 0;
        while ((pos = value.find(token, pos)) != std::string::npos) {
            value.replace(pos, token.size(), replacement);
            pos += replacement.size();
        }
    }

    static std::string findDrasticLauncher() {
        const char* candidates[] = {
            "/usr/local/bin/drastic.sh",
            "/home/ark/advanced_drastic/launch.sh",
            "/usr/local/bin/advanced_drastic.sh"
        };
        for (const char* path : candidates) if (fs::exists(path)) return path;
        return "";
    }

    static const std::vector<EmulatorDef>& knownSystems() {
        static const std::vector<EmulatorDef> defs = {
            {"gba",       "Game Boy Advance", "mgba_libretro.so",             {".gba", ".zip", ".7z"}},
            {"gbc",       "Game Boy Color",   "gambatte_libretro.so",         {".gbc", ".zip"}},
            {"gb",        "Game Boy",         "gambatte_libretro.so",         {".gb", ".zip"}},
            {"snes",      "Super Nintendo",   "snes9x_libretro.so",           {".sfc", ".smc", ".zip"}},
            {"nes",       "NES",              "fceumm_libretro.so",           {".nes", ".zip"}},
            {"n64",       "Nintendo 64",      "mupen64plus_next_libretro.so", {".n64", ".z64", ".v64", ".zip"}},
            {"nds",       "Nintendo DS",      "melonds_libretro.so",          {".nds", ".zip"}},
            {"psx",       "PlayStation",      "pcsx_rearmed_libretro.so",     {".chd", ".pbp", ".cue", ".bin", ".iso"}},
            {"psp",       "PSP",              "ppsspp_libretro.so",           {".iso", ".cso", ".pbp"}},
            {"megadrive", "Mega Drive",       "genesis_plus_gx_libretro.so",  {".md", ".bin", ".gen", ".zip"}},
            {"genesis",   "Genesis",          "genesis_plus_gx_libretro.so",  {".md", ".bin", ".gen", ".zip"}},
            {"arcade",    "Arcade",           "fbneo_libretro.so",            {".zip", ".7z"}},
            {"fbneo",     "FBNeo",            "fbneo_libretro.so",            {".zip", ".7z"}},
            {"mame",      "MAME",             "mame2003_plus_libretro.so",    {".zip", ".7z"}},
            {"neogeo",    "Neo Geo",          "fbneo_libretro.so",            {".zip", ".7z"}},
            {"dreamcast", "Dreamcast",        "flycast_libretro.so",          {".chd", ".cdi", ".gdi"}}
        };
        return defs;
    }

    static std::string artworkKeyForSystem(const std::string& systemId) {
        if (systemId == "psx") return "ps1";
        return systemId;
    }

    static std::vector<EmulatorDef> systemDefinitions(const std::string& romsRoot) {
        std::vector<EmulatorDef> defs = knownSystems();
        const char* configPaths[] = {
            "/etc/emulationstation/es_systems.cfg",
            "/home/ark/.emulationstation/es_systems.cfg",
            "/home/ark/.config/emulationstation/es_systems.cfg"
        };
        std::string xml;
        for (const char* path : configPaths) {
            std::ifstream f(path);
            if (f) { xml.assign(std::istreambuf_iterator<char>(f), {}); break; }
        }
        if (xml.empty()) return defs;

        const std::regex blockRe("<system\\b[^>]*>([\\s\\S]*?)</system>", std::regex::icase);
        const std::regex tagRe("<([a-z_]+)\\b[^>]*>([\\s\\S]*?)</\\1>", std::regex::icase);
        auto decode = [](std::string s) {
            const std::pair<const char*, const char*> replacements[] = {{"&amp;", "&"}, {"&lt;", "<"}, {"&gt;", ">"}, {"&quot;", "\\\""}, {"&apos;", "'"}};
            for (const auto& pair : replacements) {
                size_t p = 0;
                while ((p = s.find(pair.first, p)) != std::string::npos) { s.replace(p, std::strlen(pair.first), pair.second); p += std::strlen(pair.second); }
            }
            return s;
        };
        for (std::sregex_iterator it(xml.begin(), xml.end(), blockRe), end; it != end; ++it) {
            std::unordered_map<std::string, std::string> tags;
            const std::string block = (*it)[1].str();
            for (std::sregex_iterator ti(block.begin(), block.end(), tagRe), tend; ti != tend; ++ti) {
                std::string key = (*ti)[1].str(), value = decode((*ti)[2].str());
                std::transform(key.begin(), key.end(), key.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                const auto first = value.find_first_not_of(" \t\r\n");
                const auto last = value.find_last_not_of(" \t\r\n");
                value = first == std::string::npos ? "" : value.substr(first, last - first + 1);
                tags[key] = value;
            }
            if (!tags.count("name") || !tags.count("path") || !tags.count("extension") || !tags.count("command")) continue;
            fs::path romPath(tags["path"]);
            const std::string configuredPath = romPath.string();
            if (romsRoot != "/roms" && configuredPath.rfind("/roms/", 0) == 0)
                romPath = fs::path(romsRoot + configuredPath.substr(5));
            const std::string folder = romPath.filename().string();
            if (folder.empty() || !fs::exists(romPath)) continue;
            std::vector<std::string> exts;
            std::istringstream in(tags["extension"]);
            std::string ext;
            while (in >> ext) {
                if (ext.front() == '.') ext.erase(ext.begin());
                std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                if (!ext.empty()) exts.push_back("." + ext);
            }
            if (exts.empty()) continue;
            std::string pretty = tags.count("fullname") ? tags["fullname"] : tags["name"];
            EmulatorDef dynamic{folder, pretty, "", exts, folder, tags["command"]};
            auto existing = std::find_if(defs.begin(), defs.end(), [&](const EmulatorDef& d) { return d.folder == folder; });
            if (existing == defs.end()) defs.push_back(dynamic);
            else {
                existing->displayName = pretty;
                existing->exts = exts;
                existing->launchTemplate = dynamic.launchTemplate;
                existing->displayFolder = folder;
            }
        }
        (void)romsRoot;
        return defs;
    }

    static std::vector<AppItem> scanInstalledEmulators(const std::string& romsRoot, const std::string& assetsRoot) {
        std::vector<AppItem> systems;
        if (!fs::exists(romsRoot) || !fs::is_directory(romsRoot)) {
            return systems;
        }

        for (const auto& def : systemDefinitions(romsRoot)) {
            std::string sysDir = romsRoot + "/" + def.folder;
            if (!fs::exists(sysDir) || !fs::is_directory(sysDir)) continue;

            bool hasRom = false;
            for (const auto& entry : fs::directory_iterator(sysDir)) {
                if (!entry.is_regular_file()) continue;
                std::string ext = entry.path().extension().string();
                std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
                for (const auto& valid : def.exts) {
                    if (ext == valid) { hasRom = true; break; }
                }
                if (hasRom) break;
            }
            if (!hasRom) continue;

            AppItem item;
            item.id = "emu_" + def.folder;
            item.title = def.displayName;
            item.subtitle = "Emulator";
            item.systemId = def.folder;
            item.kind = ItemKind::EmulatorSystem;
            const std::string artKey = artworkKeyForSystem(def.folder);
            const std::string userCover = assetsRoot + "/emulators/covers/" + artKey + ".png";
            const std::string sysIcon = assetsRoot + "/icons/emu_" + def.folder + ".png";
            if (fs::exists(userCover)) {
                item.coverPath = userCover;
                item.iconPath = userCover;
            } else {
                item.iconPath = fs::exists(sysIcon) ? sysIcon : (assetsRoot + "/icons/glyph_emulators.png");
            }
            const std::string bundledBackground = assetsRoot + "/emulators/backgrounds/" + artKey + ".png";
            if (fs::exists(bundledBackground)) item.bgPath = bundledBackground;
            for (const std::string& base : {"/roms/madora", "/roms2/madora"}) {
                if (fs::exists(base + "/backgrounds/" + def.folder + ".png")) item.bgPath = base + "/backgrounds/" + def.folder + ".png";
                if (fs::exists(base + "/logos/" + def.folder + ".png")) item.logoPath = base + "/logos/" + def.folder + ".png";
            }
            systems.push_back(item);
        }
        return systems;
    }

    static std::vector<AppItem> scanSystemRoms(const std::string& romsRoot, const std::string& systemId, const std::string& assetsRoot,
                                               const std::vector<std::string>& preferences = {}) {
        std::vector<AppItem> roms;
        std::string sysDir = romsRoot + "/" + systemId;
        if (!fs::exists(sysDir) || !fs::is_directory(sysDir)) return roms;

        EmulatorDef matched{};
        for (const auto& d : systemDefinitions(romsRoot)) {
            if (d.folder == systemId) { matched = d; break; }
        }

        for (const auto& entry : fs::directory_iterator(sysDir)) {
            if (!entry.is_regular_file()) continue;
            std::string ext = entry.path().extension().string();
            std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
            bool ok = false;
            for (const auto& valid : matched.exts) {
                if (ext == valid) { ok = true; break; }
            }
            if (!ok) continue;

            std::string stem = entry.path().stem().string();
            AppItem rom;
            rom.id = "rom_" + systemId + "_" + stem;
            rom.title = stem;
            rom.subtitle = matched.displayName;
            rom.systemId = systemId;
            rom.kind = ItemKind::RomGame;
            const std::string bundledBackground = assetsRoot + "/emulators/backgrounds/" + artworkKeyForSystem(systemId) + ".png";
            if (fs::exists(bundledBackground)) rom.bgPath = bundledBackground;

            std::string coverCandidates[] = {
                sysDir + "/images/" + stem + "-image.png",
                sysDir + "/images/" + stem + ".png",
                sysDir + "/imgs/" + stem + ".png",
                sysDir + "/media/box2dfront/" + stem + ".png",
                sysDir + "/boxart/" + stem + ".png"
            };
            rom.iconPath = assetsRoot + "/icons/glyph_emulators.png";
            for (const auto& c : coverCandidates) {
                if (fs::exists(c)) {
                    rom.coverPath = c;
                    rom.iconPath = c;
                    break;
                }
            }

            std::string selectedCore;
            const std::string corePrefix = "emulator_" + systemId + "=";
            for (const auto& pref : preferences) if (pref.rfind(corePrefix, 0) == 0) { selectedCore = pref.substr(corePrefix.size()); break; }
            if (!selectedCore.empty() && selectedCore != "default" && selectedCore != "drastic" &&
                selectedCore != "ppsspp" && selectedCore.rfind("core:", 0) != 0)
                selectedCore = "core:" + selectedCore;
            const std::string selectedKind = selectedCore.rfind("core:", 0) == 0 ? "core" :
                                             selectedCore == "drastic" ? "drastic" : "default";
            // A saved choice can disappear after a package update. Keep the
            // game visible, but do not silently launch a different emulator.
            if ((selectedKind == "core" && (installedCorePath(selectedCore.substr(5)).empty() ||
                 findExecutable({"retroarch", "retroarch32"}).empty())) ||
                (selectedCore == "ppsspp" && findPpssppLauncher().empty()) ||
                (selectedKind == "drastic" && findDrasticLauncher().empty())) {
                roms.push_back(rom);
                continue;
            }
            if (selectedKind == "drastic" && systemId == "nds") {
                const std::string launcher = findDrasticLauncher();
                if (!launcher.empty()) {
                    rom.launchCmd = "sudo perfmax On; nice -n -19 " + shellQuote(launcher) + " " +
                                    shellQuote(entry.path().string()) + "; sudo perfnorm";
                }
            }
            if (selectedCore == "ppsspp" && systemId == "psp") {
                const std::string launcher = findPpssppLauncher();
                if (!launcher.empty())
                    rom.launchCmd = shellQuote(launcher) + " " + shellQuote(entry.path().string());
            }
            if (rom.launchCmd.empty() && selectedKind == "core") {
                const std::string coreFile = selectedCore.substr(5);
                const std::string corePath = installedCorePath(coreFile);
                const std::string retroarch = findExecutable({"retroarch", "retroarch32"});
                if (!corePath.empty() && !retroarch.empty())
                    rom.launchCmd = shellQuote(retroarch) + " -L " + shellQuote(corePath) + " " + shellQuote(entry.path().string());
                // An explicit core must never fall back to the system command.
                if (rom.launchCmd.empty()) { roms.push_back(rom); continue; }
            }
            if (rom.launchCmd.empty() && !matched.launchTemplate.empty()) {
                rom.launchCmd = matched.launchTemplate;
                if (!selectedCore.empty() && selectedKind == "core" && rom.launchCmd.find("retroarch") != std::string::npos) {
                    const std::string coreFile = selectedCore.substr(5);
                    std::string corePath;
                    for (const auto& candidate : {std::string("/home/ark/.config/retroarch/cores/") + coreFile,
                                                  std::string("/opt/retroarch/cores/") + coreFile}) {
                        if (fs::exists(candidate)) { corePath = candidate; break; }
                    }
                    if (!corePath.empty()) {
                        const std::regex coreArg("(-L\\s+)(\\\"?)[^\\s\\\"']+\\.so");
                        rom.launchCmd = std::regex_replace(rom.launchCmd, coreArg, "$1$2" + corePath, std::regex_constants::format_first_only);
                    }
                }
                std::string path = entry.path().string();
                const std::string quoted = shellQuote(path);
                // ArkOS's Drastic command has historically used a perfmax governor
                // placeholder before the actual launcher. Madora launches outside
                // EmulationStation, so normalize that prefix to ArkOS's supported form.
                const size_t drasticPos = rom.launchCmd.find("drastic");
                const size_t perfPos = rom.launchCmd.find("perfmax");
                if (systemId == "nds" && drasticPos != std::string::npos && perfPos != std::string::npos && perfPos < drasticPos) {
                    const size_t end = rom.launchCmd.find(';', perfPos);
                    if (end != std::string::npos) rom.launchCmd.replace(perfPos, end - perfPos, "perfmax On");
                }
                replaceAll(rom.launchCmd, "\"%ROM%\"", "%ROM%");
                replaceAll(rom.launchCmd, "'%ROM%'", "%ROM%");
                replaceAll(rom.launchCmd, "%ROM_RAW%", quoted);
                replaceAll(rom.launchCmd, "%ROM_FILE%", quoted);
                replaceAll(rom.launchCmd, "%BASENAME%", shellQuote(entry.path().stem().string()));
                replaceAll(rom.launchCmd, "%GOVERNOR%", "On");
                replaceAll(rom.launchCmd, "%ROM%", quoted);
            } else if (rom.launchCmd.empty() && systemId == "nds" && !findDrasticLauncher().empty()) {
                const std::string launcher = findDrasticLauncher();
                rom.launchCmd = "sudo perfmax On; nice -n -19 " + shellQuote(launcher) + " " +
                                shellQuote(entry.path().string()) + "; sudo perfnorm";
            } else if (rom.launchCmd.empty()) {
                std::string core = matched.retroarchCore;
                std::string corePath;
                if (selectedKind == "core") {
                    const std::string coreFile = selectedCore.substr(5);
                    for (const auto& candidate : {std::string("/home/ark/.config/retroarch/cores/") + coreFile,
                                                  std::string("/opt/retroarch/cores/") + coreFile}) {
                        if (fs::exists(candidate)) { core = coreFile; corePath = candidate; break; }
                    }
                }
                if (corePath.empty()) {
                    const std::string homeCore = "/home/ark/.config/retroarch/cores/" + core;
                    corePath = fs::exists(homeCore) ? homeCore : "/opt/retroarch/cores/" + core;
                }
                const bool heavySystem = (systemId == "n64" || systemId == "psp" || systemId == "dreamcast" || systemId == "nds");
                const std::string raCmd = "retroarch -L " + shellQuote(corePath) + " " +
                                          shellQuote(entry.path().string());
                rom.launchCmd = heavySystem
                    ? ("(sudo perfmax On >/dev/null 2>&1 || true); " + raCmd + "; (sudo perfnorm >/dev/null 2>&1 || true)")
                    : raCmd;
            }
            roms.push_back(rom);
        }

        std::sort(roms.begin(), roms.end(), [](const AppItem& a, const AppItem& b) {
            return a.title < b.title;
        });
        return roms;
    }

    static int launchRom(const std::string& cmd) {
#ifdef __linux__
        return std::system(cmd.c_str());
#else
        (void)cmd;
        return 0;
#endif
    }
};

} // namespace madora
