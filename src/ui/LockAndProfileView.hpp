#pragma once
#include "DrawUtils.hpp"
#include "Animations.hpp"
#include "TextureCache.hpp"
#include "../core/Types.hpp"
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <vector>
#include <string>
#include <algorithm>
#include <unordered_map>

namespace madora {

class LockAndProfileView {
public:
    static constexpr int MAX_USERS = 9;
    PopupTransition anim;
    PopupTransition profileAnim;
    int oobeStep = 0;       // 0..5
    int previousOobeStep = 0;
    bool oobeInitialized = false;
    AnimValue oobeTransition;
    int oobeChoice = 0;     // Used for Language (0=ES,1=EN) & Theme (0=Light,1=Dark)
    int selectedProfile = 0;
    int lockRecommendationIdx = 0;
    int suspendBtnIdx = 0;  // 0 = Si (A), 1 = No (B)

    void setOobeStep(int step) {
        step = std::max(0, std::min(5, step));
        if (!oobeInitialized) {
            oobeStep = previousOobeStep = step;
            oobeTransition.snap(1.0f);
            oobeInitialized = true;
            return;
        }
        if (step == oobeStep) return;
        previousOobeStep = oobeStep;
        oobeStep = step;
        oobeTransition.snap(0.0f);
        oobeTransition.target = 1.0f;
        oobeTransition.speed = 9.0f;
    }

    void updateOobe(float dt) { oobeTransition.update(dt); }

    static void renderClockPill(SDL_Renderer* r, TTF_Font* fontSm, const ThemeColors& th,
                                const std::string& clockStr, float alpha = 1.0f) {
        GlassCache::drawGlass(r, 526, 12, 98, 34, 17, false, th, alpha);
        drawText(r, fontSm, clockStr, 575, 29, th.textPrimary, true, true, alpha);
    }

    // 6-step First-Time OOBE (never shown again once completed)
    void renderOobe(SDL_Renderer* r, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm,
                    const ThemeColors& th, const std::string& clockStr) {
        GlassCache::drawBackdrop(r, th);
        renderClockPill(r, fontSm, th, clockStr);

        // Step indicator dots (6 steps)
        for (int s = 0; s < 6; ++s) {
            int dx = 260 + s * 22;
            fillRoundedRect(r, dx, 30, 12, 6, 3, s == oobeStep ? th.focusBorder : th.cardBorder);
        }

        auto renderStep = [&](int step, float alpha) {
        if (step == 0) {
            drawText(r, fontLg, "Bienvenido a R36s", 320, 130, th.textPrimary, true, true, alpha);
            drawText(r, fontSm, "Una nueva experiencia de uso para tu consola", 320, 168, th.textMuted, true, true, alpha);
            GlassCache::drawGlass(r, 200, 310, 240, 58, 29, true, th, alpha);
            drawText(r, fontMd, "empecemos", 320, 339, th.textPrimary, true, true, alpha);
        } else if (step == 1) {
            GlassCache::drawGlass(r, 48, 86, 544, 286, 24, false, th, alpha);
            drawText(r, fontLg, "Términos de uso", 320, 126, th.textPrimary, true, true, alpha);
            drawText(r, fontSm, "Madora OS es una interfaz personalizada para consolas RK3326.", 320, 184, th.textMuted, true, true, alpha);
            drawText(r, fontSm, "Cada perfil guarda su propia configuración en EASYROMS/madora/users.", 320, 212, th.textMuted, true, true, alpha);
            drawText(r, fontSm, "Al continuar aceptas el uso bajo tu propia responsabilidad.", 320, 240, th.textMuted, true, true, alpha);
            GlassCache::drawGlass(r, 190, 302, 260, 48, 24, true, th, alpha);
            drawText(r, fontMd, "(A) Aceptar y continuar", 320, 326, th.textPrimary, true, true, alpha);
        } else if (step == 2) {
            GlassCache::drawGlass(r, 48, 86, 544, 286, 24, false, th, alpha);
            drawText(r, fontLg, "Términos de uso de ports", 320, 126, th.textPrimary, true, true, alpha);
            drawText(r, fontSm, "Los ports y PortMaster ejecutan motores nativos en tu consola.", 320, 184, th.textMuted, true, true, alpha);
            drawText(r, fontSm, "Algunos ports requieren archivos originales de tus juegos legales.", 320, 212, th.textMuted, true, true, alpha);
            drawText(r, fontSm, "Madora no incluye ROMs ni archivos protegidos por derechos.", 320, 240, th.textMuted, true, true, alpha);
            GlassCache::drawGlass(r, 190, 302, 260, 48, 24, true, th, alpha);
            drawText(r, fontMd, "(A) Aceptar y continuar", 320, 326, th.textPrimary, true, true, alpha);
        } else if (step == 3) {
            drawText(r, fontLg, "Idioma / Language", 320, 126, th.textPrimary, true, true, alpha);
            GlassCache::drawGlass(r, 110, 210, 190, 88, 24, oobeChoice == 0, th, alpha);
            drawText(r, fontMd, "Español", 205, 254, th.textPrimary, true, true, alpha);
            GlassCache::drawGlass(r, 340, 210, 190, 88, 24, oobeChoice == 1, th, alpha);
            drawText(r, fontMd, "English", 435, 254, th.textPrimary, true, true, alpha);
            drawText(r, fontSm, "Izquierda/Derecha para elegir · (A) Confirmar", 320, 356, th.textMuted, true, true, alpha);
        } else if (step == 4) {
            drawText(r, fontLg, "Modo claro u oscuro", 320, 126, th.textPrimary, true, true, alpha);
            GlassCache::drawGlass(r, 110, 210, 190, 88, 24, oobeChoice == 0, th, alpha);
            drawText(r, fontMd, "Claro (Light)", 205, 254, th.textPrimary, true, true, alpha);
            GlassCache::drawGlass(r, 340, 210, 190, 88, 24, oobeChoice == 1, th, alpha);
            drawText(r, fontMd, "Oscuro (Dark)", 435, 254, th.textPrimary, true, true, alpha);
            drawText(r, fontSm, "Izquierda/Derecha para ver · (A) Confirmar", 320, 356, th.textMuted, true, true, alpha);
        } else {
            drawText(r, fontLg, "Crea tu cuenta", 320, 130, th.textPrimary, true, true, alpha);
            drawText(r, fontSm, "Tu perfil guardará tema, juegos, carpetas y partidas.", 320, 172, th.textMuted, true, true, alpha);
            GlassCache::drawGlass(r, 180, 260, 280, 62, 31, true, th, alpha);
            drawText(r, fontMd, "(A) Crear usuario", 320, 291, th.textPrimary, true, true, alpha);
        }
        };
        const float progress = easeOutCubic(oobeTransition.current);
        if (previousOobeStep != oobeStep && oobeTransition.current < 1.0f)
            renderStep(previousOobeStep, 1.0f - progress);
        renderStep(oobeStep, progress);
    }

    // 14.png: Multi-user profile selector (up to 9 users + "+" button)
    void renderProfiles(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm,
                        const ThemeColors& th, const std::vector<std::string>& users,
                        const std::unordered_map<std::string, std::string>& avatarPaths,
                        const std::string& clockStr) {
        (void)fontMd;
        GlassCache::drawBackdrop(r, th);
        renderClockPill(r, fontSm, th, clockStr);

        fillRoundedRect(r, 0, 0, 640, 480, 0, {18, 38, 104, 255}, 0.28f);
        drawText(r, fontLg, "¿Quién usa Madora?", 320, 78, th.textPrimary, true, true);
        drawText(r, fontSm, "Elige un perfil para cargar sus juegos y ajustes", 320, 108, th.textMuted, true, true);

        bool canAdd = (static_cast<int>(users.size()) < MAX_USERS);
        int total = static_cast<int>(users.size()) + (canAdd ? 1 : 0);
        int cols = std::min(5, total);
        int circleSz = (total <= 4) ? 112 : 96;
        int gapX = (total <= 4) ? 28 : 16;
        int gapY = 28;
        int rows = (total + cols - 1) / cols;
        int startY = (rows == 1) ? 180 : 142;

        for (int i = 0; i < total; ++i) {
            int row = i / cols;
            int col = i % cols;
            int rowCount = (row == rows - 1) ? (total - row * cols) : cols;
            int rowW = rowCount * circleSz + (rowCount - 1) * gapX;
            int startX = (640 - rowW) / 2;
            int cx = startX + col * (circleSz + gapX);
            int cy = startY + row * (circleSz + gapY);

            bool sel = (i == selectedProfile);
            GlassCache::drawGlass(r, cx, cy, circleSz, circleSz, 24, sel, th);
            if (i < (int)users.size()) {
                SDL_Texture* avatar = nullptr;
                auto avatarIt = avatarPaths.find(users[i]);
                if (avatarIt != avatarPaths.end()) avatar = texCache.get(r, avatarIt->second);
                if (avatar) {
                    SDL_SetTextureAlphaMod(avatar, 255);
                    int inset = circleSz / 7;
                    SDL_Rect dst{cx + inset, cy + inset, circleSz - inset * 2, circleSz - inset * 2};
                    SDL_RenderCopy(r, avatar, nullptr, &dst);
                } else {
                    std::string initial = users[i].empty() ? "m" : users[i].substr(0, 1);
                    drawText(r, fontLg, initial, cx + circleSz / 2, cy + circleSz / 2, th.textPrimary, true, true);
                }
                drawText(r, fontSm, users[i], cx + circleSz / 2, cy + circleSz + 15,
                         sel ? th.textPrimary : th.textMuted, true, true);
            } else {
                drawText(r, fontLg, "+", cx + circleSz / 2, cy + circleSz / 2, th.textPrimary, true, true);
                drawText(r, fontSm, "Nuevo", cx + circleSz / 2, cy + circleSz + 15,
                         sel ? th.textPrimary : th.textMuted, true, true);
            }
        }
    }

    // 11.png: Lockscreen with Continue sidebar (3DS/Switch style) + push "FN" to Home
    void renderLockscreen(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm,
                          const ThemeColors& th, const std::vector<AppItem>& recommendations, bool isSuspended,
                          const std::string& activeUser, const std::string& avatarPath,
                          const std::string& clockStr, const std::string& assetsRoot,
                          const std::string& nowPlaying, int availableMemoryMb, SDL_Texture* wallpaperTex = nullptr) {
        SDL_Texture* art = nullptr;
        if (lockRecommendationIdx >= 0 && lockRecommendationIdx < static_cast<int>(recommendations.size())) {
            const auto& selected = recommendations[lockRecommendationIdx];
            if (!selected.bgPath.empty()) art = texCache.get(r, selected.bgPath);
            else if (!selected.coverPath.empty()) art = texCache.get(r, selected.coverPath);
        }
        if (!art) art = wallpaperTex;
        GlassCache::drawBackdrop(r, th, art);
        if (art) {
            SDL_SetTextureAlphaMod(art, 38);
            SDL_Rect blur1{-10, -8, 660, 496}, blur2{10, 8, 660, 496};
            SDL_RenderCopy(r, art, nullptr, &blur1);
            SDL_RenderCopy(r, art, nullptr, &blur2);
            fillRoundedRect(r, 0, 0, 640, 480, 0, {8, 12, 26, 255}, 0.45f);
            SDL_SetTextureAlphaMod(art, 255);
        }

        fillRoundedRect(r, 0, 0, 640, 480, 0, {7, 12, 28, 255}, 0.25f);
        renderClockPill(r, fontMd, th, clockStr);

        GlassCache::drawGlass(r, 20, 18, 298, 72, 27, false, th);
        GlassCache::drawGlass(r, 34, 31, 48, 48, 24, false, th);
        SDL_Texture* avatar = avatarPath.empty() ? nullptr : texCache.get(r, avatarPath);
        if (avatar) {
            SDL_Rect dst{39, 36, 38, 38};
            SDL_RenderCopy(r, avatar, nullptr, &dst);
        } else {
            drawText(r, fontLg, activeUser.empty() ? "m" : activeUser.substr(0, 1), 58, 55,
                     th.textPrimary, true, true);
        }
        drawText(r, fontMd, "Bienvenido, " + activeUser, 98, 43, th.textPrimary);
        const bool pausedMusic = isSuspended && !recommendations.empty() && recommendations[0].id == "drawer_music";
        drawText(r, fontSm, pausedMusic ? "ArOa Music en pausa · listo para reanudar" :
                 (isSuspended ? "Juego en pausa · estado guardado en memoria" : "Elige algo para continuar"),
                 98, 69, th.textMuted);

        drawText(r, fontMd, "Recomendado para ti", 36, 128, th.textPrimary);
        const int cardW = 174, cardH = 206, gap = 18, startX = 32;
        for (int i = 0; i < static_cast<int>(recommendations.size()) && i < 3; ++i) {
            const int x = startX + i * (cardW + gap);
            const int y = 150;
            const bool selected = i == lockRecommendationIdx;
            const int lift = selected ? 8 : 0;
            GlassCache::drawGlass(r, x, y - lift, cardW, cardH, 24, selected, th);
            const auto& item = recommendations[i];
            const std::string& artPath = !item.coverPath.empty() ? item.coverPath : item.iconPath;
            SDL_Texture* tex = artPath.empty() ? nullptr : texCache.get(r, artPath);
            if (tex) {
                SDL_Rect dst{x + 10, y + 10 - lift, cardW - 20, 144};
                SDL_RenderCopy(r, tex, nullptr, &dst);
            }
            std::string title = item.title;
            if (title.size() > 21) title = title.substr(0, 18) + "...";
            drawText(r, fontSm, title, x + cardW / 2, y + 169 - lift,
                     selected ? th.textPrimary : th.textMuted, true, true);
            if (isSuspended && item.id.rfind("rom_", 0) == 0 && selected) {
                drawText(r, fontSm, "A · Reanudar", x + cardW / 2, y + 191 - lift,
                         th.focusBorder, true, true);
            }
        }
        if (recommendations.empty()) drawText(r, fontSm, "Instala juegos para ver recomendaciones", 320, 250, th.textMuted, true, true);

        GlassCache::drawGlass(r, 574, 18, 46, 46, 23, false, th);
        SDL_Texture* homeIcon = texCache.get(r, assetsRoot + "/icons/glyph_home.png");
        if (homeIcon) { SDL_Rect dst{582, 26, 30, 30}; SDL_RenderCopy(r, homeIcon, nullptr, &dst); }
        drawText(r, fontSm, "B · Inicio", 596, 78, th.textMuted, true, true);

        GlassCache::drawGlass(r, 32, 390, 576, 56, 20, false, th);
        if (!nowPlaying.empty()) drawText(r, fontSm, "♫  Ahora suena: " + nowPlaying, 50, 414, th.textPrimary);
        else drawText(r, fontSm, "A · Abrir    B · Inicio    L/R · Recomendaciones", 50, 414, th.textMuted);
        std::string memory = availableMemoryMb >= 0 ? ("RAM libre: " + std::to_string(availableMemoryMb) + " MB") : "RAM libre: —";
        drawTextRight(r, fontSm, memory, 590, 414, th.textMuted);
    }

    // 3DS/Switch-style prompt: "¿DESEAS SALIR DE [JUEGO]?" (Si con A, No con B)
    void renderSuspendPrompt(SDL_Renderer* r, TTF_Font* fontMd, TTF_Font* fontSm,
                             const ThemeColors& th, const std::string& activeTitle, int availableMemoryMb) {
        fillRoundedRect(r, 0, 0, 640, 480, 0, th.tintOverlay, 0.72f);
        GlassCache::drawGlass(r, 85, 130, 470, 220, 26, true, th);

        drawText(r, fontMd, "¿DESEAS SALIR DE " + activeTitle + "?", 320, 176, th.textPrimary, true, true);
        drawText(r, fontSm, "El juego está pausado y ocupa RAM.", 320, 212, th.textMuted, true, true);
        drawText(r, fontSm, availableMemoryMb >= 0 ? "RAM libre: " + std::to_string(availableMemoryMb) + " MB · cerrarlo libera memoria" : "Cerrarlo libera su memoria",
                 320, 234, th.textMuted, true, true);

        GlassCache::drawGlass(r, 130, 260, 175, 46, 23, suspendBtnIdx == 0, th);
        drawText(r, fontSm, "(A) Cerrar y abrir nuevo", 217, 283, th.textPrimary, true, true);

        GlassCache::drawGlass(r, 335, 260, 175, 46, 23, suspendBtnIdx == 1, th);
        drawText(r, fontSm, "(B) No", 422, 283, th.textPrimary, true, true);
    }
};

} // namespace madora
