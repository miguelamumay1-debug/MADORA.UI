#pragma once
#include "DrawUtils.hpp"
#include "Animations.hpp"
#include "TextureCache.hpp"
#include "../core/InputManager.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>
#ifdef __linux__
#include <unistd.h>
#include <sys/wait.h>
#endif

namespace madora {
class ShopView {
public:
    struct Port { std::string file, title, detail; };
    PopupTransition anim;
    std::vector<Port> ports;
    int selected = 0;
    bool confirm = false, busy = false;
    std::string message, root, worker, roms;
    int pid = -1;

    void open(const std::string& assets, const std::string& romRoot) {
        roms = romRoot; root = romRoot + "/madora/shop"; worker = assets + "/madora_shop.py";
        std::error_code ec;
        std::filesystem::create_directories(root, ec);
        selected = 0; confirm = false; load(); anim.open();
        if (ports.empty() && !busy) start(false);
    }
    void load() {
        ports.clear();
        std::ifstream in(root + "/catalog.tsv");
        std::string line;
        while (std::getline(in, line)) {
            auto a = line.find('\t'), b = line.find('\t', a == std::string::npos ? 0 : a + 1);
            if (a != std::string::npos && b != std::string::npos)
                ports.push_back({line.substr(0,a), line.substr(a+1,b-a-1), line.substr(b+1)});
        }
        if (selected >= (int)ports.size()) selected = 0;
    }
    void start(bool install) {
        if (busy) return;
#ifdef __linux__
        if (install && ports.empty()) return;
        pid = fork();
        if (pid == 0) {
            if (install) execlp("python3", "python3", worker.c_str(), root.c_str(), "install", ports[selected].file.c_str(), roms.c_str(), (char*)nullptr);
            else execlp("python3", "python3", worker.c_str(), root.c_str(), "catalog", (char*)nullptr);
            _exit(127);
        }
        if (pid < 0) { message = "No se pudo iniciar la tienda"; pid = -1; return; }
        busy = true; message = install ? "Instalando con PortMaster..." : "Actualizando catálogo...";
#else
        message = "La tienda requiere la consola Linux";
#endif
    }
    void poll() {
#ifdef __linux__
        if (!busy || pid <= 0) return;
        int status = 0;
        if (waitpid(pid, &status, WNOHANG) != pid) return;
        busy = false; pid = -1;
        std::ifstream in(root + "/status.txt");
        std::string state; std::getline(in, state); std::getline(in, message);
        if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
            if (state != "error" || message.empty()) message = "No se pudo completar la operación";
        }
        load();
#endif
    }
    bool action(NavAction act) {
        if (confirm) {
            if (act == NavAction::A) { confirm = false; start(true); }
            else if (act == NavAction::B) confirm = false;
            return true;
        }
        if (act == NavAction::B) { anim.close(); return false; }
        if (busy) return true;
        if (act == NavAction::X) start(false);
        if (!ports.empty()) {
            if (act == NavAction::Up) selected = (selected + (int)ports.size() - 1) % (int)ports.size();
            if (act == NavAction::Down) selected = (selected + 1) % (int)ports.size();
            if (act == NavAction::A) confirm = true;
        }
        return true;
    }
    void render(SDL_Renderer* r, TextureCache& cache, const std::string& assets, TTF_Font* lg, TTF_Font* md, TTF_Font* sm, const ThemeColors& th) const {
        MadoraDesignEngine::drawBackground(r, th);
        if (auto* icon = cache.get(r, assets + "/icons/madora_shop.png")) {
            SDL_Rect dst{22, 16, 44, 44}; SDL_RenderCopy(r, icon, nullptr, &dst);
        }
        drawText(r, lg, "Madora Shop", 76, 20, th.textPrimary);
        drawText(r, sm, "Catálogo oficial de PortMaster", 76, 52, th.textMuted);
        if (!message.empty()) drawTextWrapped(r, sm, message, 24, 80, 590, 1, th.textMuted);
        if (ports.empty() && !busy) drawText(r, md, "Pulsa X para cargar el catálogo", 320, 240, th.textMuted, true);
        int first = std::max(0, selected - 4);
        for (int i = first; i < (int)ports.size() && i < first + 5; ++i) {
            int y = 112 + (i-first)*52;
            MadoraDesignEngine::drawPanel(r, 20, y, 600, 46, 14, i == selected, th);
            drawText(r, md, ports[i].title, 36, y+12, th.textPrimary);
        }
        if (!ports.empty()) {
            const auto& detail = ports[selected].detail;
            drawTextWrapped(r, sm, detail.substr(0, 220), 24, 380, 590, 2, th.textMuted);
        }
        drawText(r, sm, "A instalar   ·   X actualizar catálogo   ·   B volver", 320, 454, th.textMuted, true);
        if (confirm && !ports.empty()) {
            MadoraDesignEngine::drawPanel(r, 68, 166, 504, 140, 22, true, th);
            drawTextWrapped(r, md, "¿Instalar " + ports[selected].title + "?", 92, 188, 456, 2, th.textPrimary);
            drawText(r, sm, "A confirmar   ·   B cancelar", 320, 272, th.textMuted, true);
        }
    }
};
}
