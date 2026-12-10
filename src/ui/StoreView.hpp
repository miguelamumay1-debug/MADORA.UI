#pragma once
#include "DrawUtils.hpp"
#include "Animations.hpp"
#include "TextureCache.hpp"
#include "../core/Types.hpp"
#include "../core/AudioManager.hpp"
#include "../core/InputManager.hpp"
#include "../core/PortMasterStore.hpp"
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <algorithm>
#include <atomic>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace madora {

class StoreView {
public:
    PopupTransition anim;
    std::vector<StoreEntry> entries;
    int tabIdx = 1; // 0=installed, 1=all ports, 2=search
    int selected = 0;
    std::string searchQuery;
    std::string statusMsg = "Catálogo oficial de PortMaster · A: Instalar · L1/R1: Sección · B: Volver";
    std::function<void()> onPortInstalled;
    std::function<void()> onOpenSearch;

    StoreView() = default;
    ~StoreView() { if (worker.joinable()) worker.join(); }
    StoreView(const StoreView&) = delete;
    StoreView& operator=(const StoreView&) = delete;

    void loadCatalog(const std::string&) {}

    void refreshCatalog(const std::string& portsDir) {
        if (busy.load()) return;
        if (worker.joinable()) worker.join();
        busy.store(true);
        completed.store(false);
        {
            std::lock_guard<std::mutex> lock(resultMutex);
            workerStatus = "Conectando con el catálogo oficial de PortMaster…";
            workerEntries.clear();
            operationSucceeded = false;
            wasInstall = false;
        }
        worker = std::thread([this, portsDir]() {
            std::vector<StoreEntry> catalog;
            std::string error;
            bool ok = PortMasterStore::loadOfficialCatalog(portsDir, catalog, error);
            {
                std::lock_guard<std::mutex> lock(resultMutex);
                workerEntries = std::move(catalog);
                workerStatus = ok ? (error.empty() ? "Catálogo actualizado: " : error + " · ") + std::to_string(workerEntries.size()) + " ports" : error;
                operationSucceeded = ok;
                wasInstall = false;
            }
            completed.store(true);
        });
    }

    // Called on the UI thread each frame to consume results from background I/O.
    void update() {
        if (!completed.exchange(false)) return;
        if (worker.joinable()) worker.join();
        std::string message;
        bool installed = false;
        bool success = false;
        std::string installedId;
        {
            std::lock_guard<std::mutex> lock(resultMutex);
            message = workerStatus;
            success = operationSucceeded;
            installed = wasInstall;
            installedId = workerTargetId;
            if (!workerEntries.empty()) {
                entries = std::move(workerEntries);
                std::sort(entries.begin(), entries.end(), [](const StoreEntry& a, const StoreEntry& b) {
                    return lower(a.name) < lower(b.name);
                });
            }
        }
        if (installed && success) {
            for (auto& entry : entries) if (entry.id == installedId) entry.installed = true;
        }
        statusMsg = message;
        busy.store(false);
        clampSelection();
        if (installed && success && onPortInstalled) onPortInstalled();
    }

    std::vector<StoreEntry*> filtered() {
        std::vector<StoreEntry*> out;
        std::string query = lower(searchQuery);
        for (auto& e : entries) {
            if (tabIdx == 0 && !e.installed) continue;
            if (tabIdx == 2 && !query.empty() && lower(e.name + " " + e.description + " " + e.author).find(query) == std::string::npos) continue;
            out.push_back(&e);
        }
        return out;
    }

    bool handleAction(NavAction act, AudioManager& audio, const std::string& portsDir) {
        if (!anim.active || anim.closing) return false;
        auto list = filtered();
        int n = static_cast<int>(list.size());
        switch (act) {
            case NavAction::L1: tabIdx = (tabIdx + 2) % 3; selected = 0; audio.play("move"); return true;
            case NavAction::R1: tabIdx = (tabIdx + 1) % 3; selected = 0; audio.play("move"); return true;
            case NavAction::SearchCombo:
            case NavAction::Y: tabIdx = 2; selected = 0; audio.play("select"); if (onOpenSearch) onOpenSearch(); return true;
            case NavAction::Left: if (n > 0) selected = (selected - 1 + n) % n; audio.play("move"); return true;
            case NavAction::Right: if (n > 0) selected = (selected + 1) % n; audio.play("move"); return true;
            case NavAction::Up: if (selected > 0) selected = std::max(0, selected - 3); audio.play("move"); return true;
            case NavAction::Down: if (selected + 3 < n) selected += 3; else if (selected + 1 < n) selected = n - 1; audio.play("move"); return true;
            case NavAction::A:
                if (busy.load()) { audio.play("error"); return true; }
                if (n > 0 && selected < n) {
                    StoreEntry entry = *list[selected];
                    if (entry.installed) { statusMsg = entry.name + " ya está instalado"; audio.play("select"); return true; }
                    if (entry.downloadUrl.empty()) { statusMsg = "Este port no tiene un paquete descargable"; audio.play("error"); return true; }
                    startInstall(portsDir, entry);
                    audio.play("open");
                }
                return true;
            case NavAction::B: audio.play("back"); anim.close(); return false;
            default: break;
        }
        return true;
    }

    void render(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm,
                const ThemeColors& th, const std::string& activeUser) {
        if (!anim.active) return;
        float a = anim.alpha();
        int offsetY = static_cast<int>(anim.lift());
        MadoraDesignEngine::drawBackground(r, th);
        MadoraDesignEngine::drawPanel(r, 24, 24 + offsetY, 48, 48, 24, false, th, a);
        std::string init = activeUser.empty() ? "m" : activeUser.substr(0, 1);
        drawText(r, fontLg, init, 48, 48 + offsetY, th.textPrimary, true, true, a);

        const char* tabs[] = {"Instalados", "Catálogo", "Buscar"};
        int widths[] = {116, 112, 90};
        int tx = 126;
        for (int t = 0; t < 3; ++t) {
            bool active = tabIdx == t;
            if (active) MadoraDesignEngine::drawPanel(r, tx, 30 + offsetY, widths[t], 36, 18, false, th, a);
            drawText(r, fontMd, tabs[t], tx + widths[t] / 2, 48 + offsetY,
                     active ? th.textPrimary : th.textMuted, true, true, a);
            tx += widths[t] + 8;
        }

        auto list = filtered();
        clampSelection(static_cast<int>(list.size()));
        const int pageStart = (selected / 6) * 6;
        int startX = 46, startY = 92 + offsetY, cardW = 170, cardH = 145, gapX = 18, gapY = 12;
        for (int slot = 0; slot < 6 && pageStart + slot < static_cast<int>(list.size()); ++slot) {
            int i = pageStart + slot;
            int col = slot % 3, row = slot / 3;
            int cx = startX + col * (cardW + gapX), cy = startY + row * (cardH + gapY);
            bool sel = i == selected;
            MadoraDesignEngine::drawPanel(r, cx, cy, cardW, cardH, 22, sel, th, a);
            SDL_Texture* icon = list[i]->iconPath.empty() ? nullptr : texCache.get(r, list[i]->iconPath);
            if (icon) {
                SDL_SetTextureAlphaMod(icon, static_cast<Uint8>(255 * a));
                SDL_Rect dst{cx + (cardW - 58) / 2, cy + 10, 58, 58};
                SDL_RenderCopy(r, icon, nullptr, &dst);
            } else {
                MadoraDesignEngine::drawPanel(r, cx + (cardW - 54) / 2, cy + 12, 54, 54, 16, sel, th, a);
                drawText(r, fontMd, "P", cx + cardW / 2, cy + 39, th.focusBorder, true, true, a);
            }
            drawText(r, fontSm, list[i]->name, cx + cardW / 2, cy + 82, th.textPrimary, true, true, a);
            drawText(r, fontSm, list[i]->installed ? "Instalado" : (list[i]->author.empty() ? "PortMaster" : list[i]->author),
                     cx + cardW / 2, cy + 105, sel ? th.focusBorder : th.textMuted, true, true, a);
            if (sel && !list[i]->description.empty()) drawText(r, fontSm, list[i]->description, cx + cardW / 2, cy + 127, th.textMuted, true, true, a);
        }
        std::string message = busy.load() ? getWorkerStatus() : statusMsg;
        if (list.empty() && !busy.load()) message = searchQuery.empty() ? "No se encontraron ports en esta sección" : "No hay resultados para: " + searchQuery;
        if (!list.empty()) {
            const int pages = static_cast<int>((list.size() + 5) / 6);
            const int curPage = (pageStart / 6) + 1;
            message = "Pág. " + std::to_string(curPage) + "/" + std::to_string(pages) + " · " + std::to_string(list.size()) + " ports · " + message;
        }
        drawText(r, fontSm, message, 320, 434 + offsetY, th.textMuted, true, true, a);
    }

private:
    std::atomic<bool> busy{false};
    std::atomic<bool> completed{false};
    std::thread worker;
    mutable std::mutex resultMutex;
    std::vector<StoreEntry> workerEntries;
    std::string workerStatus;
    bool operationSucceeded = false;
    bool wasInstall = false;
    std::string workerTargetId;

    static std::string lower(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return s;
    }
    void clampSelection(int size = -1) {
        if (size < 0) size = static_cast<int>(filtered().size());
        selected = size <= 0 ? 0 : std::clamp(selected, 0, size - 1);
    }
    std::string getWorkerStatus() const { std::lock_guard<std::mutex> lock(resultMutex); return workerStatus; }
    void startInstall(const std::string& portsDir, const StoreEntry& entry) {
        if (worker.joinable()) worker.join();
        busy.store(true);
        completed.store(false);
        {
            std::lock_guard<std::mutex> lock(resultMutex);
            workerStatus = "Descargando e instalando " + entry.name + " con PortMaster…";
            workerEntries.clear();
            operationSucceeded = false;
            wasInstall = true;
            workerTargetId = entry.id;
        }
        worker = std::thread([this, portsDir, entry]() {
            std::string error;
            bool ok = PortMasterStore::install(portsDir, entry, error);
            {
                std::lock_guard<std::mutex> lock(resultMutex);
                workerStatus = ok ? entry.name + " se instaló correctamente" : error;
                operationSucceeded = ok;
                wasInstall = true;
            }
            completed.store(true);
        });
    }
};

} // namespace madora
