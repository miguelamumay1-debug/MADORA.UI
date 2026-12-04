#pragma once
#include "Types.hpp"
#include <string>
#include <vector>
#include <cstdio>
#include <ctime>
#include <sstream>
#include <fstream>
#include <cstdlib>
#include <cstdio>
#include <algorithm>

#ifdef __linux__
#include <sys/statvfs.h>
#include <sys/wait.h>
#endif

namespace madora {

class SystemBackend {
public:
    static std::string runCmd(const std::string& cmd) {
#ifdef _WIN32
        (void)cmd;
        return "";
#else
        std::string result;
        FILE* pipe = popen((cmd + " 2>/dev/null").c_str(), "r");
        if (!pipe) return "";
        char buf[256];
        while (fgets(buf, sizeof(buf), pipe) != nullptr) {
            result += buf;
        }
        pclose(pipe);
        return result;
#endif
    }

    static std::string getClockString(bool use24h) {
        std::time_t now = std::time(nullptr);
        std::tm* tmNow = std::localtime(&now);
        char buf[16];
        std::strftime(buf, sizeof(buf), use24h ? "%H:%M" : "%I:%M %p", tmNow);
        return std::string(buf);
    }

    static int getBatteryPercent() {
#ifdef __linux__
        const char* paths[] = {
            "/sys/class/power_supply/battery/capacity",
            "/sys/class/power_supply/rk817-battery/capacity",
            "/sys/class/power_supply/BAT0/capacity"
        };
        for (const char* p : paths) {
            std::ifstream f(p);
            int val = -1;
            if (f >> val) return val;
        }
#endif
        return 85; // Desktop preview fallback
    }

    static int getAvailableMemoryMB() {
#ifdef __linux__
        std::ifstream f("/proc/meminfo");
        std::string key, unit;
        long value = 0, availableKb = 0;
        while (f >> key >> value >> unit) {
            if (key == "MemAvailable:") { availableKb = value; break; }
            std::string rest;
            std::getline(f, rest);
        }
        if (availableKb > 0) return static_cast<int>(availableKb / 1024);
#endif
        return -1;
    }

    static bool isWifiConnected(std::string& outSsid) {
#ifdef __linux__
        std::string res = runCmd("nmcli -t -f ACTIVE,SSID dev wifi | grep '^yes:' | head -n1");
        if (res.rfind("yes:", 0) == 0) {
            outSsid = res.substr(4);
            while (!outSsid.empty() && (outSsid.back() == '\n' || outSsid.back() == '\r')) outSsid.pop_back();
            return !outSsid.empty();
        }
        outSsid = "";
        return false;
#else
        outSsid = "Madora-WiFi";
        return true;
#endif
    }

    static std::vector<WifiNetwork> scanWifi() {
        std::vector<WifiNetwork> list;
#ifdef __linux__
        runCmd("nmcli dev wifi rescan");
        std::string raw = runCmd("nmcli -t -f IN-USE,SSID,SIGNAL,SECURITY dev wifi list");
        std::istringstream iss(raw);
        std::string line;
        while (std::getline(iss, line)) {
            if (line.empty()) continue;
            std::vector<std::string> cols;
            std::stringstream ss(line);
            std::string item;
            while (std::getline(ss, item, ':')) cols.push_back(item);
            if (cols.size() >= 4 && !cols[1].empty()) {
                WifiNetwork net;
                net.connected = (cols[0] == "*");
                net.ssid = cols[1];
                try { net.signal = std::stoi(cols[2]); } catch (...) { net.signal = 50; }
                net.secured = !cols[3].empty() && cols[3] != "--";
                list.push_back(net);
            }
        }
#else
        list.push_back({"Madora-Home-5G", 92, true, true});
        list.push_back({"Guest-Network", 68, true, false});
        list.push_back({"Open-Hotspot", 45, false, false});
#endif
        return list;
    }

    static bool connectWifi(const std::string& ssid, const std::string& password) {
#ifdef __linux__
        std::string cmd = "nmcli dev wifi connect \"" + ssid + "\"";
        if (!password.empty()) cmd += " password \"" + password + "\"";
        std::string out = runCmd(cmd);
        return out.find("successfully") != std::string::npos;
#else
        (void)ssid; (void)password;
        return true;
#endif
    }

    static void setWifiEnabled(bool enabled) {
#ifdef __linux__
        runCmd(enabled ? "nmcli radio wifi on" : "nmcli radio wifi off");
#else
        (void)enabled;
#endif
    }

    static void setSystemVolume(int percent) {
#ifdef __linux__
        runCmd("amixer sset 'Master' " + std::to_string(percent) + "% >/dev/null");
        runCmd("amixer sset 'Playback' " + std::to_string(percent) + "% >/dev/null");
#else
        (void)percent;
#endif
    }

    static bool setAudioOutput(int output) {
#ifdef __linux__
        // RK817 based dArkOS devices expose the speaker/headphone route as an
        // ALSA enum. Keep Automatic under the OS's headphone-jack policy.
        if (output == 0) return true;
        const char* route = output == 1 ? "SPK" : "HP";
        const std::string command = std::string("amixer sset 'Playback Path' ") + route +
                                    " >/dev/null 2>&1 && amixer sset Playback unmute >/dev/null 2>&1";
        const int status = std::system(command.c_str());
        return status != -1 && WIFEXITED(status) && WEXITSTATUS(status) == 0;
#else
        (void)output;
        return true;
#endif
    }

    static std::string findDarkosWifiScript() {
#ifdef __linux__
        const char* cands[] = {
            "/opt/system/Tools/Wifi.sh",
            "/opt/system/Tools/WiFi.sh",
            "/opt/tools/Wifi.sh",
            "/roms/tools/Wifi.sh",
            "/roms2/tools/Wifi.sh",
            "/usr/local/bin/wifi.sh"
        };
        for (const char* p : cands) {
            if (std::ifstream(p).good()) return std::string(p);
        }
#endif
        return "";
    }

    static void setBrightness(int percent) {
#ifdef __linux__
        int p = std::max(0, std::min(100, percent));
        std::string cmd =
            "for b in /sys/class/backlight/*; do "
            "  if [ -f \"$b/max_brightness\" ] && [ -f \"$b/brightness\" ]; then "
            "    max=$(cat \"$b/max_brightness\"); "
            "    val=$(( max * " + std::to_string(p) + " / 100 )); "
            "    echo $val | sudo tee \"$b/brightness\" >/dev/null 2>&1 || echo $val > \"$b/brightness\" 2>/dev/null; "
            "  fi; "
            "done";
        runCmd(cmd);
#else
        (void)percent;
#endif
    }

    static std::string getIpAddress() {
#ifdef __linux__
        std::string ip = runCmd("hostname -I | awk '{print $1}'");
        while (!ip.empty() && (ip.back() == '\n' || ip.back() == '\r')) ip.pop_back();
        return ip.empty() ? "Disconnected" : ip;
#else
        return "192.168.1.42";
#endif
    }

    static std::string getHostname() {
#ifdef __linux__
        std::string value = runCmd("hostname");
        while (!value.empty() && (value.back() == '\n' || value.back() == '\r')) value.pop_back();
        return value.empty() ? "Desconocido" : value;
#else
        return "Madora-R36S";
#endif
    }

    static std::string getCpuTemp() {
#ifdef __linux__
        std::ifstream f("/sys/class/thermal/thermal_zone0/temp");
        int milli = 0;
        if (f >> milli) return std::to_string(milli / 1000) + " C";
#endif
        return "42 C";
    }

    static void setPowerSaver(bool enabled) {
#ifdef __linux__
        const char* requested = enabled ? "powersave" : "ondemand";
        const std::string script = std::string(
            "for g in /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor; do "
            "[ -e \"$g\" ] || continue; "
            "avail=$(cat \"$(dirname \"$g\")/scaling_available_governors\" 2>/dev/null); "
            "target='") + requested +
            "'; case \" $avail \" in *\" $target \"*) ;; *) "
            "case \" $avail \" in *\" schedutil \"*) target=schedutil ;; *\" ondemand \"*) target=ondemand ;; *) target=performance ;; esac ;; esac; "
            "echo \"$target\" | sudo -n tee \"$g\" >/dev/null 2>&1 || echo \"$target\" > \"$g\" 2>/dev/null; "
            "done";
        runCmd(script);
#else
        (void)enabled;
#endif
    }

    static bool setRetroArchOption(const std::string& key, const std::string& value) {
#ifdef __linux__
        // dArkOS ships both 64-bit and 32-bit RetroArch builds. Updating only
        // retroarch.cfg leaves many systems (which launch retroarch32) untouched.
        std::vector<std::string> roots;
        const char* home = std::getenv("HOME");
        if (home && *home) roots.emplace_back(home);
        roots.emplace_back("/home/ark");
        roots.emplace_back("/root");
        std::vector<std::string> paths;
        for (const auto& root : roots) {
            paths.push_back(root + "/.config/retroarch/retroarch.cfg");
            paths.push_back(root + "/.config/retroarch32/retroarch.cfg");
        }
        paths.push_back("/opt/retroarch/config/retroarch/retroarch.cfg");
        bool updatedAny = false;
        std::vector<std::string> seen;
        for (const auto& path : paths) {
            if (std::find(seen.begin(), seen.end(), path) != seen.end()) continue;
            seen.push_back(path);
            std::ifstream in(path);
            if (!in) continue;
            std::vector<std::string> lines;
            std::string line;
            bool found = false;
            while (std::getline(in, line)) {
                const auto first = line.find_first_not_of(" \t");
                const std::string trimmed = first == std::string::npos ? std::string() : line.substr(first);
                if (trimmed.rfind(key + " =", 0) == 0 || trimmed.rfind(key + "=", 0) == 0) {
                    line = key + " = \"" + value + "\"";
                    found = true;
                }
                lines.push_back(line);
            }
            if (!found) lines.push_back(key + " = \"" + value + "\"");
            const std::string tempPath = path + ".madora.tmp";
            std::ofstream out(tempPath, std::ios::trunc);
            if (!out) continue;
            for (const auto& entry : lines) out << entry << '\n';
            out.close();
            if (!out || std::rename(tempPath.c_str(), path.c_str()) != 0) {
                std::remove(tempPath.c_str());
                continue;
            }
            updatedAny = true;
        }
        return updatedAny;
#else
        (void)key; (void)value;
#endif
        return false;
    }

    static std::string getStorageFree(const std::string& path) {
#ifdef __linux__
        struct statvfs st{};
        if (statvfs(path.c_str(), &st) == 0) {
            double gb = (static_cast<double>(st.f_bavail) * st.f_frsize) / (1024.0 * 1024.0 * 1024.0);
            char buf[32];
            snprintf(buf, sizeof(buf), "%.1f GB free", gb);
            return std::string(buf);
        }
#else
        (void)path;
#endif
        return "24.6 GB free";
    }

    static void rebootSystem() {
#ifdef __linux__
        runCmd("sudo systemctl reboot || reboot");
#endif
    }

    static void shutdownSystem() {
#ifdef __linux__
        runCmd("sudo systemctl poweroff || poweroff");
#endif
    }

    static bool suspendSystem() {
#ifdef __linux__
        const int status = std::system("sync && (systemctl suspend || sudo -n systemctl suspend) >/dev/null 2>&1");
        return status != -1 && WIFEXITED(status) && WEXITSTATUS(status) == 0;
#else
        return false;
#endif
    }
};

} // namespace madora
