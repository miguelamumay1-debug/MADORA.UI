#pragma once
#include "Types.hpp"
#include <filesystem>
#include <fstream>
#include <vector>
#include <algorithm>
#include <unordered_set>

namespace fs = std::filesystem;

namespace madora {

class PortManager {
public:
    static std::string findAroaScript(const std::string& portsDir) {
        std::vector<std::string> dirs = { portsDir, "/roms/ports", "/roms2/ports" };
        for (const auto& d : dirs) {
            if (!fs::exists(d) || !fs::is_directory(d)) continue;
            for (const auto& entry : fs::directory_iterator(d)) {
                if (entry.is_regular_file() && entry.path().extension() == ".sh") {
                    std::string low = entry.path().stem().string();
                    std::transform(low.begin(), low.end(), low.begin(), ::tolower);
                    if (low.find("aroa") != std::string::npos) return entry.path().string();
                } else if (entry.is_directory()) {
                    std::string sub = entry.path().string() + "/ArOa.sh";
                    if (fs::exists(sub)) return sub;
                }
            }
        }
        return "";
    }

    static std::vector<AppItem> scanTools() {
        std::vector<AppItem> tools;
        std::unordered_set<std::string> seen;
        const char* toolDirs[] = {
            "/opt/system/Tools",
            "/opt/tools",
            "/roms/tools",
            "/roms2/tools"
        };
        for (const char* td : toolDirs) {
            if (!fs::exists(td) || !fs::is_directory(td)) continue;
            for (const auto& entry : fs::recursive_directory_iterator(
                     td, fs::directory_options::skip_permission_denied)) {
                if (!entry.is_regular_file() || entry.path().extension() != ".sh") continue;
                std::string name = entry.path().stem().string();
                if (seen.count(name)) continue;
                seen.insert(name);
                AppItem t;
                t.id = "tool_" + name;
                t.title = name;
                t.subtitle = "dArkOS Tool";
                t.launchCmd = entry.path().string();
                t.kind = ItemKind::SystemApp;
                tools.push_back(t);
            }
        }
        std::sort(tools.begin(), tools.end(), [](const AppItem& a, const AppItem& b) {
            return a.title < b.title;
        });
        return tools;
    }

    static std::vector<AppItem> scanPorts(const std::string& portsDir, const std::string& assetsRoot) {
        std::vector<AppItem> ports;
        std::unordered_set<std::string> seen;

        std::vector<std::string> searchDirs = { portsDir };
        if (portsDir != "/roms/ports" && fs::exists("/roms/ports")) searchDirs.push_back("/roms/ports");
        if (portsDir != "/roms2/ports" && fs::exists("/roms2/ports")) searchDirs.push_back("/roms2/ports");

        for (const auto& dir : searchDirs) {
            if (!fs::exists(dir) || !fs::is_directory(dir)) continue;

            for (const auto& entry : fs::directory_iterator(dir)) {
                if (!entry.is_regular_file() || entry.path().extension() != ".sh") continue;
                std::string stem = entry.path().stem().string();
                if (stem == "ArOa" || stem == "aroa") continue; // Dedicated Music app card
                if (seen.count(stem)) continue;
                seen.insert(stem);

                AppItem item;
                item.id = "port_" + stem;
                item.title = stem;
                item.subtitle = "PortMaster";
                item.launchCmd = entry.path().string();
                item.kind = ItemKind::PortGame;

                std::string lower = stem;
                std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);

                std::string covers[] = {
                    "/roms/madora/covers/" + stem + ".png",
                    "/roms/madora/covers/" + stem + ".jpg",
                    "/roms2/madora/covers/" + stem + ".png",
                    "/roms2/madora/covers/" + stem + ".jpg",
                    dir + "/" + stem + "/cover.png",
                    dir + "/" + stem + "/cover.jpg",
                    dir + "/" + lower + "/cover.png",
                    dir + "/" + lower + "/cover.jpg",
                    dir + "/" + stem + "/screenshot.png",
                    dir + "/" + stem + "/screenshot.jpg",
                    dir + "/" + lower + "/screenshot.png",
                    dir + "/" + lower + "/screenshot.jpg",
                    dir + "/imgs/" + stem + ".png",
                    dir + "/images/" + stem + ".png",
                    dir + "/imgs/" + lower + ".png"
                };
                item.iconPath = assetsRoot + "/icons/glyph_ports.png";
                for (const auto& c : covers) {
                    if (fs::exists(c)) {
                        item.coverPath = c;
                        item.iconPath = c;
                        break;
                    }
                }
                // Check EASYROMS/madora/backgrounds and EASYROMS/madora/logos
                for (const std::string& base : {"/roms/madora", "/roms2/madora"}) {
                    for (const std::string& ext : {".png", ".jpg"}) {
                        if (item.bgPath.empty() && fs::exists(base + "/backgrounds/" + stem + ext))
                            item.bgPath = base + "/backgrounds/" + stem + ext;
                        if (item.bgPath.empty() && fs::exists(base + "/backgrounds/" + lower + ext))
                            item.bgPath = base + "/backgrounds/" + lower + ext;
                        if (item.logoPath.empty() && fs::exists(base + "/logos/" + stem + ext))
                            item.logoPath = base + "/logos/" + stem + ext;
                        if (item.logoPath.empty() && fs::exists(base + "/logos/" + lower + ext))
                            item.logoPath = base + "/logos/" + lower + ext;
                    }
                }
                // Ports often ship their own artwork beside the launch script.
                // Prefer backgrounds/fanart for the backdrop and cover/logo for the card.
                const std::string gameDir = fs::exists(dir + "/" + lower) ? dir + "/" + lower : dir + "/" + stem;
                if (fs::exists(gameDir) && fs::is_directory(gameDir)) {
                    std::vector<fs::directory_entry> artwork;
                    for (const auto& file : fs::directory_iterator(gameDir, fs::directory_options::skip_permission_denied)) {
                        if (!file.is_regular_file()) continue;
                        std::string ext = file.path().extension().string();
                        std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
                        if (ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".webp") artwork.push_back(file);
                    }
                    auto findArt = [&](const std::vector<std::string>& names) -> std::string {
                        for (const auto& name : names) {
                            for (const auto& file : artwork) {
                                std::string stemName = file.path().stem().string();
                                std::transform(stemName.begin(), stemName.end(), stemName.begin(), ::tolower);
                                if (stemName == name) return file.path().string();
                            }
                        }
                        return "";
                    };
                    if (item.bgPath.empty()) item.bgPath = findArt({"background", "fanart", "backdrop", "wallpaper", "screenshot"});
                    if (item.logoPath.empty()) item.logoPath = findArt({"logo", "title", "cover", "box"});
                    if (item.coverPath.empty()) {
                        std::string cover = findArt({"cover", "box", "logo", "title", "screenshot"});
                        if (!cover.empty()) item.coverPath = item.iconPath = cover;
                    }
                }
                if (item.coverPath.empty()) {
                    std::string xmlPath = dir + "/" + lower + "/gameinfo.xml";
                    if (!fs::exists(xmlPath)) xmlPath = dir + "/" + stem + "/gameinfo.xml";
                    if (fs::exists(xmlPath)) {
                        std::ifstream xf(xmlPath);
                        std::string xml((std::istreambuf_iterator<char>(xf)), std::istreambuf_iterator<char>());
                        auto p1 = xml.find("<image>");
                        auto p2 = xml.find("</image>");
                        if (p1 != std::string::npos && p2 != std::string::npos && p2 > p1 + 7) {
                            std::string rel = xml.substr(p1 + 7, p2 - (p1 + 7));
                            if (rel.rfind("./", 0) == 0) rel = rel.substr(2);
                            std::string cand = fs::path(xmlPath).parent_path().string() + "/" + rel;
                            if (fs::exists(cand)) {
                                item.coverPath = cand;
                                item.iconPath = cand;
                            }
                        }
                    }
                }
                ports.push_back(item);
            }
        }

        // Also expose PortMaster client itself if installed in Tools
        const char* pmPaths[] = {
            "/opt/system/Tools/PortMaster/PortMaster.sh",
            "/opt/tools/PortMaster/PortMaster.sh",
            "/roms/ports/PortMaster.sh",
            "/roms2/ports/PortMaster.sh"
        };
        for (const char* pm : pmPaths) {
            if (fs::exists(pm) && !seen.count("PortMaster")) {
                AppItem pmItem;
                pmItem.id = "portmaster_client";
                pmItem.title = "PortMaster";
                pmItem.subtitle = "Manage Ports";
                pmItem.launchCmd = pm;
                pmItem.iconPath = assetsRoot + "/icons/glyph_ports.png";
                pmItem.kind = ItemKind::PortGame;
                ports.push_back(pmItem);
                break;
            }
        }

        std::sort(ports.begin(), ports.end(), [](const AppItem& a, const AppItem& b) {
            return a.title < b.title;
        });
        return ports;
    }

    static std::vector<AppItem> scanCustomWidgets(const std::string& widgetsDir) {
        std::vector<AppItem> widgets;
        if (!fs::exists(widgetsDir) || !fs::is_directory(widgetsDir)) return widgets;
        for (const auto& entry : fs::directory_iterator(widgetsDir)) {
            if (!entry.is_regular_file()) continue;
            auto ext = entry.path().extension().string();
            if (ext == ".png" || ext == ".jpg" || ext == ".jpeg") {
                AppItem w;
                w.id = "widget_" + entry.path().stem().string();
                w.title = entry.path().stem().string();
                w.subtitle = "Widget";
                w.iconPath = entry.path().string();
                w.kind = ItemKind::CustomWidget;
                if (w.title.find("_wide") != std::string::npos || w.title.find("2x1") != std::string::npos) {
                    w.spanX = 2;
                }
                widgets.push_back(w);
            }
        }
        return widgets;
    }

    static int launchPort(const std::string& shPath) {
#ifdef __linux__
        std::string cmd = "chmod +x \"" + shPath + "\" && bash \"" + shPath + "\"";
        return std::system(cmd.c_str());
#else
        (void)shPath;
        return 0;
#endif
    }
};

} // namespace madora
