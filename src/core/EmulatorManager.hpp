#pragma once
#include "Types.hpp"
#include <filesystem>
#include <vector>
#include <algorithm>

namespace fs = std::filesystem;

namespace madora {

struct EmulatorDef {
    std::string folder;
    std::string displayName;
    std::string retroarchCore;
    std::vector<std::string> exts;
};

class EmulatorManager {
public:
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

    static std::vector<AppItem> scanInstalledEmulators(const std::string& romsRoot, const std::string& assetsRoot) {
        std::vector<AppItem> systems;
        if (!fs::exists(romsRoot) || !fs::is_directory(romsRoot)) {
            return systems;
        }

        for (const auto& def : knownSystems()) {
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
            std::string sysIcon = assetsRoot + "/icons/emu_" + def.folder + ".png";
            item.iconPath = fs::exists(sysIcon) ? sysIcon : (assetsRoot + "/icons/glyph_emulators.png");
            for (const std::string& base : {"/roms/madora", "/roms2/madora"}) {
                if (fs::exists(base + "/backgrounds/" + def.folder + ".png")) item.bgPath = base + "/backgrounds/" + def.folder + ".png";
                if (fs::exists(base + "/logos/" + def.folder + ".png")) item.logoPath = base + "/logos/" + def.folder + ".png";
            }
            systems.push_back(item);
        }
        return systems;
    }

    static std::vector<AppItem> scanSystemRoms(const std::string& romsRoot, const std::string& systemId, const std::string& assetsRoot) {
        std::vector<AppItem> roms;
        std::string sysDir = romsRoot + "/" + systemId;
        if (!fs::exists(sysDir) || !fs::is_directory(sysDir)) return roms;

        EmulatorDef matched{};
        for (const auto& d : knownSystems()) {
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

            rom.launchCmd = "retroarch -L /home/ark/.config/retroarch/cores/" + matched.retroarchCore + " \"" + entry.path().string() + "\"";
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
