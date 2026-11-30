#pragma once
#include "Types.hpp"
#include <filesystem>
#include <fstream>
#include <vector>
#include <algorithm>

namespace fs = std::filesystem;

namespace madora {

class PortManager {
public:
    static std::vector<AppItem> scanPorts(const std::string& portsDir, const std::string& assetsRoot) {
        std::vector<AppItem> ports;
        if (!fs::exists(portsDir) || !fs::is_directory(portsDir)) {
            return ports;
        }

        for (const auto& entry : fs::directory_iterator(portsDir)) {
            if (entry.is_regular_file() && entry.path().extension() == ".sh") {
                AppItem item;
                item.id = "port_" + entry.path().stem().string();
                item.title = entry.path().stem().string();
                item.subtitle = "PortMaster";
                item.launchCmd = entry.path().string();
                item.kind = ItemKind::PortGame;

                // Look for matching icon in ports/imgs/ or port folder
                std::string stem = entry.path().stem().string();
                std::string img1 = portsDir + "/" + stem + "/cover.png";
                std::string img2 = portsDir + "/imgs/" + stem + ".png";
                if (fs::exists(img1)) item.iconPath = img1;
                else if (fs::exists(img2)) item.iconPath = img2;
                else item.iconPath = assetsRoot + "/icons/icon_ports.png";

                ports.push_back(item);
            }
        }
        std::sort(ports.begin(), ports.end(), [](const AppItem& a, const AppItem& b) {
            return a.title < b.title;
        });
        return ports;
    }

    static std::vector<AppItem> scanCustomWidgets(const std::string& widgetsDir) {
        std::vector<AppItem> widgets;
        if (!fs::exists(widgetsDir) || !fs::is_directory(widgetsDir)) {
            return widgets;
        }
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
                // Wide widget if filename contains _wide or 2x1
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
        std::string cmd = "chmod +x \"" + shPath + "\" && \"" + shPath + "\"";
        return std::system(cmd.c_str());
#else
        (void)shPath;
        return 0;
#endif
    }
};

} // namespace madora
