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
        const std::string candidates[] = {
            portsDir + "/ArOa.sh",
            portsDir + "/aroa.sh",
            portsDir + "/aroa/ArOa.sh",
            "/roms/ports/ArOa.sh",
            "/roms2/ports/ArOa.sh",
            "/roms/ports/aroa/ArOa.sh",
            "/roms2/ports/aroa/ArOa.sh"
        };
        for (const auto& p : candidates) {
            if (fs::exists(p)) return p;
        }
        return "";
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
                    dir + "/" + stem + "/cover.png",
                    dir + "/" + lower + "/cover.png",
                    dir + "/" + stem + "/screenshot.png",
                    dir + "/" + lower + "/screenshot.png",
                    dir + "/imgs/" + stem + ".png",
                    dir + "/images/" + stem + ".png"
                };
                item.iconPath = assetsRoot + "/icons/glyph_ports.png";
                for (const auto& c : covers) {
                    if (fs::exists(c)) {
                        item.coverPath = c;
                        item.iconPath = c;
                        break;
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
