#pragma once
#include <SDL2/SDL.h>
#include <string>
#include <vector>
#include <unordered_set>
#include <unordered_map>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <ctime>
#include <cerrno>
#include <cstdio>

#ifdef __linux__
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/wait.h>
#include <sys/ioctl.h>
#include <linux/fb.h>
#endif

namespace fs = std::filesystem;

namespace madora {

struct SessionProcInfo {
    int pid = 0;
    int ppid = 0;
    int pgid = 0;
    int sid = 0;
    char state = '?';
    unsigned long long startTime = 0;
};

class SessionManager {
public:
    static std::string logFilePath(const std::string& romsRoot = "/roms") {
#ifdef __linux__
        std::error_code ec;
        std::string dir = romsRoot + "/madora";
        if (fs::exists(dir, ec)) return dir + "/madora_lifecycle.log";
        return "/tmp/madora_lifecycle.log";
#else
        (void)romsRoot;
        return "./madora_lifecycle.log";
#endif
    }

    static void logEvent(const std::string& romsRoot, const std::string& tag, const std::string& msg) {
        std::time_t now = std::time(nullptr);
        std::tm tmBuf{};
#ifdef _WIN32
        localtime_s(&tmBuf, &now);
#else
        localtime_r(&now, &tmBuf);
#endif
        char ts[32];
        std::snprintf(ts, sizeof(ts), "%04d-%02d-%02d %02d:%02d:%02d",
                      tmBuf.tm_year + 1900, tmBuf.tm_mon + 1, tmBuf.tm_mday,
                      tmBuf.tm_hour, tmBuf.tm_min, tmBuf.tm_sec);
        const std::string line = std::string("[") + ts + "] [" + tag + "] " + msg;
        SDL_Log("%s", line.c_str());
        std::ofstream out(logFilePath(romsRoot), std::ios::app);
        if (out.is_open()) out << line << '\n';
    }

#ifdef __linux__
    static std::vector<SessionProcInfo> scanAllProcs() {
        std::vector<SessionProcInfo> all;
        std::error_code ec;
        for (fs::directory_iterator it("/proc", ec), end; !ec && it != end; it.increment(ec)) {
            const std::string name = it->path().filename().string();
            if (name.empty() || !std::all_of(name.begin(), name.end(), [](unsigned char c) { return std::isdigit(c); }))
                continue;
            int pid = 0;
            try { pid = std::stoi(name); } catch (...) { continue; }
            std::ifstream stat(it->path() / "stat");
            std::string line;
            if (!std::getline(stat, line)) continue;
            const auto close = line.rfind(')');
            if (close == std::string::npos || close + 2 >= line.size()) continue;
            std::istringstream fields(line.substr(close + 2));
            char state = 0;
            long ppid = 0, pgid = 0, sid = 0;
            if (fields >> state >> ppid >> pgid >> sid) {
                SessionProcInfo info;
                info.pid = pid;
                info.ppid = static_cast<int>(ppid);
                info.pgid = static_cast<int>(pgid);
                info.sid = static_cast<int>(sid);
                info.state = state;
                // /proc/[pid]/stat field 22 identifies this particular process
                // even if the numeric PID is later reused.
                std::string field;
                for (int n = 7; n <= 22 && fields >> field; ++n) {
                    if (n == 22) {
                        try { info.startTime = std::stoull(field); } catch (...) {}
                    }
                }
                all.push_back(info);
            }
        }
        return all;
    }

    static std::unordered_map<pid_t, std::unordered_map<int, unsigned long long>>& rememberedSessions() {
        static std::unordered_map<pid_t, std::unordered_map<int, unsigned long long>> sessions;
        return sessions;
    }
    static void forgetSession(pid_t id) { rememberedSessions().erase(id); }

    // Some ports daemonize or call setsid(), which breaks parent/session
    // relationships while leaving the actual game running. The launch wrapper
    // tags its environment so these processes can still be found after that.
    static bool hasSessionTag(pid_t pid, pid_t sessionId) {
        std::ifstream env("/proc/" + std::to_string(pid) + "/environ", std::ios::binary);
        if (!env) return false;
        std::string data((std::istreambuf_iterator<char>(env)), std::istreambuf_iterator<char>());
        const std::string tag = "MADORA_SESSION_ID=" + std::to_string(sessionId);
        size_t at = 0;
        while (at < data.size()) {
            const size_t end = data.find('\0', at);
            if (data.compare(at, (end == std::string::npos ? data.size() : end) - at, tag) == 0 &&
                (end == std::string::npos ? data.size() : end) - at == tag.size()) return true;
            if (end == std::string::npos) break;
            at = end + 1;
        }
        return false;
    }

    // Finds every process belonging to the game session, including descendants
    // that changed process group or session.
    static std::vector<SessionProcInfo> listSessionTree(pid_t sessionId, bool includeTagged = false) {
        std::vector<SessionProcInfo> matched;
        if (sessionId <= 1) return matched;
        const auto all = scanAllProcs();
        std::unordered_set<int> tracked;
        auto& remembered = rememberedSessions()[sessionId];
        bool leaderReused = false;
        auto leader = remembered.find(static_cast<int>(sessionId));
        for (const auto& p : all)
            if (p.pid == sessionId && leader != remembered.end() && leader->second != p.startTime)
                leaderReused = true;
        for (const auto& p : all) {
            auto it = remembered.find(p.pid);
            if (it != remembered.end() && it->second == p.startTime && p.startTime)
                tracked.insert(p.pid);
        }
        // Once the shell launcher exits, descendants may have changed both
        // session and parent. Recover them by the inherited per-launch tag.
        const bool leaderPresent = std::any_of(all.begin(), all.end(), [&](const SessionProcInfo& p) {
            return p.pid == sessionId && (!leaderReused || remembered.find(p.pid) == remembered.end() ||
                                           remembered[p.pid] == p.startTime);
        });
        if (includeTagged || !leaderPresent) {
            for (const auto& p : all)
                if (isLiveState(p.state) && hasSessionTag(p.pid, sessionId)) tracked.insert(p.pid);
        }
        for (const auto& p : all) {
            if (!leaderReused && (p.sid == sessionId || p.pgid == sessionId || p.pid == sessionId)) {
                tracked.insert(p.pid);
            }
        }
        bool added = true;
        while (added) {
            added = false;
            for (const auto& p : all) {
                if (tracked.count(p.ppid) && !tracked.count(p.pid)) {
                    tracked.insert(p.pid);
                    added = true;
                }
            }
        }
        for (const auto& p : all) {
            if (tracked.count(p.pid)) {
                matched.push_back(p);
                if (p.startTime) remembered[p.pid] = p.startTime;
            }
        }
        return matched;
    }

    static bool isLiveState(char state) {
        return state != 'Z' && state != 'X';
    }

    static bool isStoppedState(char state) {
        return state == 'T' || state == 't';
    }

    static bool processCommandContains(pid_t pid, const std::string& marker) {
        if (pid <= 1 || marker.empty()) return false;
        std::string command;
        {
            std::ifstream comm("/proc/" + std::to_string(pid) + "/comm");
            if (comm) std::getline(comm, command);
        }
        std::ifstream cmdline("/proc/" + std::to_string(pid) + "/cmdline", std::ios::binary);
        if (cmdline) {
            std::string args((std::istreambuf_iterator<char>(cmdline)), std::istreambuf_iterator<char>());
            std::replace(args.begin(), args.end(), '\0', ' ');
            command += " " + args;
        }
        std::transform(command.begin(), command.end(), command.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
        std::string loweredMarker = marker;
        std::transform(loweredMarker.begin(), loweredMarker.end(), loweredMarker.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
        return command.find(loweredMarker) != std::string::npos;
    }

    static bool terminateCommand(const std::string& marker) {
        if (marker.empty()) return true;
        auto collect = [&]() {
            std::vector<SessionProcInfo> matches;
            for (const auto& process : scanAllProcs()) {
                if (process.pid != getpid() && isLiveState(process.state) &&
                    processCommandContains(process.pid, marker)) matches.push_back(process);
            }
            return matches;
        };
        auto stillAlive = [&](const SessionProcInfo& target) {
            for (const auto& process : scanAllProcs()) {
                if (process.pid == target.pid && process.startTime == target.startTime &&
                    isLiveState(process.state) && processCommandContains(process.pid, marker)) return true;
            }
            return false;
        };
        auto matches = collect();
        for (const auto& process : matches) kill(process.pid, SIGSTOP);
        for (const auto& process : matches) kill(process.pid, SIGCONT);
        for (const auto& process : matches) kill(process.pid, SIGTERM);
        for (int attempt = 0; attempt < 40; ++attempt) {
            const bool alive = std::any_of(matches.begin(), matches.end(), stillAlive);
            if (!alive) return true;
            usleep(25000);
        }
        for (const auto& process : matches) if (stillAlive(process)) kill(process.pid, SIGKILL);
        for (int attempt = 0; attempt < 40; ++attempt) {
            const bool alive = std::any_of(matches.begin(), matches.end(), stillAlive);
            if (!alive) return true;
            usleep(10000);
        }
        return std::none_of(matches.begin(), matches.end(), stillAlive);
    }

    static bool isSessionAlive(pid_t sessionId, bool includeTagged = false) {
        for (const auto& p : listSessionTree(sessionId, includeTagged)) {
            if (isLiveState(p.state)) return true;
        }
        return false;
    }

    static bool signalSessionTree(pid_t sessionId, int sig, bool includeTagged = false) {
        if (sessionId <= 1) return false;
        // Signal only process identities discovered for this launch. Sending
        // to a numeric process group can hit an unrelated process group after
        // PID reuse, and misses children that called setsid().
        bool sent = false;
        for (const auto& p : listSessionTree(sessionId, includeTagged)) {
            if (isLiveState(p.state) && kill(p.pid, sig) == 0) sent = true;
        }
        return sent;
    }

    static bool suspendSession(pid_t sessionId, const std::string& keepAliveCommand = {}) {
        if (sessionId <= 1 || !isSessionAlive(sessionId, true)) return false;
        auto shouldStop = [&](const SessionProcInfo& process) {
            return isLiveState(process.state) && !processCommandContains(process.pid, keepAliveCommand);
        };
        for (const auto& process : listSessionTree(sessionId, true))
            if (shouldStop(process)) kill(process.pid, SIGSTOP);
        for (int attempt = 0; attempt < 35; ++attempt) {
            const auto tree = listSessionTree(sessionId, true);
            bool anyLive = false;
            bool allStopped = true;
            for (const auto& p : tree) {
                if (!isLiveState(p.state) || processCommandContains(p.pid, keepAliveCommand)) continue;
                anyLive = true;
                if (!isStoppedState(p.state)) {
                    allStopped = false;
                    kill(p.pid, SIGSTOP);
                }
            }
            if (!anyLive) return false;
            if (allStopped) return true;
            usleep(20000);
        }
        // A partial stop can leave a port frozen while the UI believes it
        // failed to suspend. Roll back every stopped child on failure.
        for (const auto& process : listSessionTree(sessionId, true))
            if (shouldStop(process) && isStoppedState(process.state)) kill(process.pid, SIGCONT);
        return false;
    }

    static bool resumeSession(pid_t sessionId) {
        if (sessionId <= 1 || !isSessionAlive(sessionId, true)) return false;
        signalSessionTree(sessionId, SIGCONT, true);
        for (int attempt = 0; attempt < 25; ++attempt) {
            const auto tree = listSessionTree(sessionId, true);
            bool anyLive = false;
            bool anyStopped = false;
            for (const auto& p : tree) {
                if (!isLiveState(p.state)) continue;
                anyLive = true;
                if (isStoppedState(p.state)) {
                    anyStopped = true;
                    kill(p.pid, SIGCONT);
                }
            }
            if (!anyLive) return false;
            if (!anyStopped) return true;
            usleep(20000);
        }
        // If a driver leaves one member stopped, put the whole session back
        // into a known suspended state before returning failure to the UI.
        signalSessionTree(sessionId, SIGSTOP, true);
        const auto finalTree = listSessionTree(sessionId, true);
        bool anyLive = false;
        for (const auto& p : finalTree) {
            if (!isLiveState(p.state)) continue;
            anyLive = true;
            if (isStoppedState(p.state)) return false;
        }
        return anyLive;
    }

    static bool terminateSession(pid_t sessionId) {
        if (sessionId <= 1) return false;
        // Keep identities for descendants that detach or get reparented when
        // the launch script exits. Never signal a reused PID.
        std::unordered_map<int, unsigned long long> tracked;
        auto refresh = [&]() {
            for (const auto& p : listSessionTree(sessionId, true))
                if (p.startTime && p.pid != getpid()) tracked[p.pid] = p.startTime;
            std::vector<int> live;
            for (const auto& p : scanAllProcs()) {
                auto it = tracked.find(p.pid);
                if (it != tracked.end() && it->second == p.startTime && isLiveState(p.state))
                    live.push_back(p.pid);
            }
            return live;
        };
        auto live = refresh();
        for (int pid : live) kill(pid, SIGSTOP);
        live = refresh();
        // Resume first so save handlers can run, then request a clean exit.
        for (int pid : live) kill(pid, SIGCONT);
        for (int pid : live) kill(pid, SIGTERM);
        for (int attempt = 0; attempt < 40 && !live.empty(); ++attempt) {
            usleep(25000);
            live = refresh();
        }
        for (int pid : live) kill(pid, SIGKILL);
        for (int attempt = 0; attempt < 40 && !live.empty(); ++attempt) {
            usleep(10000);
            live = refresh();
        }
        int status = 0;
        while (waitpid(sessionId, &status, WNOHANG) < 0 && errno == EINTR) {}
        if (live.empty()) forgetSession(sessionId);
        return live.empty();
    }

    static SDL_Surface* captureFramebufferSurface(pid_t sessionId, std::string& outTempPath) {
        outTempPath.clear();
        int fb = open("/dev/fb0", O_RDONLY);
        if (fb < 0) return nullptr;

        struct fb_var_screeninfo vinfo{};
        struct fb_fix_screeninfo finfo{};
        if (ioctl(fb, FBIOGET_VSCREENINFO, &vinfo) < 0 || ioctl(fb, FBIOGET_FSCREENINFO, &finfo) < 0) {
            close(fb);
            return nullptr;
        }
        if (vinfo.xres == 0 || vinfo.yres == 0 || (vinfo.bits_per_pixel != 16 && vinfo.bits_per_pixel != 24 && vinfo.bits_per_pixel != 32) || finfo.line_length == 0) {
            close(fb);
            return nullptr;
        }

        const size_t stride = finfo.line_length;
        const size_t totalBytes = stride * vinfo.yres;
        const off_t offset = static_cast<off_t>(vinfo.yoffset) * static_cast<off_t>(stride);
        std::vector<uint8_t> raw(totalBytes);
        size_t readTotal = 0;
        while (readTotal < totalBytes) {
            ssize_t n = pread(fb, raw.data() + readTotal, totalBytes - readTotal, offset + static_cast<off_t>(readTotal));
            if (n <= 0) break;
            readTotal += static_cast<size_t>(n);
        }
        close(fb);
        if (readTotal < totalBytes) return nullptr;

        SDL_Surface* surf = SDL_CreateRGBSurfaceWithFormat(0, static_cast<int>(vinfo.xres), static_cast<int>(vinfo.yres), 32, SDL_PIXELFORMAT_RGBA32);
        if (!surf) return nullptr;

        bool hasNonBlack = false;
        const int bpp = static_cast<int>(vinfo.bits_per_pixel / 8);
        for (uint32_t y = 0; y < vinfo.yres; ++y) {
            const uint8_t* srcRow = raw.data() + y * stride;
            uint8_t* dstRow = static_cast<uint8_t*>(surf->pixels) + y * surf->pitch;
            for (uint32_t x = 0; x < vinfo.xres; ++x) {
                uint8_t r = 0, g = 0, b = 0;
                const uint8_t* px = srcRow + x * bpp;
                if (vinfo.bits_per_pixel == 16) {
                    uint16_t val = static_cast<uint16_t>(px[0] | (px[1] << 8));
                    r = static_cast<uint8_t>(((val >> 11) & 0x1F) * 255 / 31);
                    g = static_cast<uint8_t>(((val >> 5) & 0x3F) * 255 / 63);
                    b = static_cast<uint8_t>((val & 0x1F) * 255 / 31);
                } else if (vinfo.bits_per_pixel == 24) {
                    b = px[0]; g = px[1]; r = px[2];
                } else {
                    uint32_t val = static_cast<uint32_t>(px[0] | (px[1] << 8) | (px[2] << 16) | (px[3] << 24));
                    auto extract = [&](const fb_bitfield& bf, uint8_t fallbackShift) -> uint8_t {
                        uint32_t shift = bf.length > 0 ? bf.offset : fallbackShift;
                        uint32_t len = bf.length > 0 ? bf.length : 8;
                        uint32_t mask = (1U << len) - 1U;
                        return static_cast<uint8_t>(((val >> shift) & mask) * 255U / mask);
                    };
                    r = extract(vinfo.red, 16);
                    g = extract(vinfo.green, 8);
                    b = extract(vinfo.blue, 0);
                }
                if ((x & 15) == 0 && (y & 15) == 0 && (r > 4 || g > 4 || b > 4)) hasNonBlack = true;
                dstRow[x * 4 + 0] = r;
                dstRow[x * 4 + 1] = g;
                dstRow[x * 4 + 2] = b;
                dstRow[x * 4 + 3] = 255;
            }
        }

        if (!hasNonBlack) {
            SDL_FreeSurface(surf);
            return nullptr;
        }

        outTempPath = "/tmp/madora_suspend_" + std::to_string(sessionId) + ".bmp";
        if (SDL_SaveBMP(surf, outTempPath.c_str()) != 0) {
            outTempPath.clear();
        }
        return surf;
    }

    // Release/re-acquire DRM master on /dev/dri/card* without destroying SDL_Window/Renderer
    // so KMSDRM ports (e.g. gmloader/Geometry Dash, box86, RetroArch) can own the display.
    static bool setDrmMaster(bool acquire) {
        constexpr unsigned long kDrmSetMaster = 0x641eUL;
        constexpr unsigned long kDrmDropMaster = 0x641fUL;
        std::error_code ec;
        bool touched = false;
        bool allOk = true;
        for (fs::directory_iterator it("/proc/self/fd", ec), end; !ec && it != end; it.increment(ec)) {
            const std::string fdName = it->path().filename().string();
            if (fdName.empty() || !std::all_of(fdName.begin(), fdName.end(), [](unsigned char c) { return std::isdigit(c); }))
                continue;
            char target[256];
            ssize_t len = readlink(it->path().c_str(), target, sizeof(target) - 1);
            if (len <= 0) continue;
            target[len] = '\0';
            if (std::string(target).rfind("/dev/dri/card", 0) != 0) continue;
            int fd = 0;
            try { fd = std::stoi(fdName); } catch (...) { continue; }
            touched = true;
            if (ioctl(fd, acquire ? kDrmSetMaster : kDrmDropMaster, 0) != 0) {
                allOk = false;
            }
        }
        return !touched || allOk;
    }
#endif
};

} // namespace madora
