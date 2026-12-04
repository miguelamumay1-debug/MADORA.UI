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

namespace madora {

class LockAndProfileView {
public:
    static constexpr int MAX_USERS = 9;
    PopupTransition anim;
    int oobeStep = 0;       // 0..5
    int previousOobeStep = 0;
    bool oobeInitialized = false;
    AnimValue oobeTransition;
    int oobeChoice = 0;     // Used for Language (0=ES,1=EN) & Theme (0=Light,1=Dark)
    int selectedProfile = 0;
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
    void renderProfiles(SDL_Renderer* r, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm,
                        const ThemeColors& th, const std::vector<std::string>& users,
                        const std::string& clockStr) {
        (void)fontMd;
        GlassCache::drawBackdrop(r, th);
        renderClockPill(r, fontSm, th, clockStr);

        drawText(r, fontLg, "Bienvenido de vuelta a R36s", 320, 82, th.textPrimary, true, true);

        bool canAdd = (static_cast<int>(users.size()) < MAX_USERS);
        int total = static_cast<int>(users.size()) + (canAdd ? 1 : 0);
        int cols = std::min(5, total);
        int circleSz = (total <= 4) ? 104 : 84;
        int gapX = (total <= 4) ? 26 : 18;
        int gapY = 34;
        int rows = (total + cols - 1) / cols;
        int startY = (rows == 1) ? 190 : 142;

        for (int i = 0; i < total; ++i) {
            int row = i / cols;
            int col = i % cols;
            int rowCount = (row == rows - 1) ? (total - row * cols) : cols;
            int rowW = rowCount * circleSz + (rowCount - 1) * gapX;
            int startX = (640 - rowW) / 2;
            int cx = startX + col * (circleSz + gapX);
            int cy = startY + row * (circleSz + gapY);

            bool sel = (i == selectedProfile);
            GlassCache::drawGlass(r, cx, cy, circleSz, circleSz, circleSz / 2, sel, th);
            if (i < (int)users.size()) {
                std::string initial = users[i].empty() ? "m" : users[i].substr(0, 1);
                drawText(r, fontLg, initial, cx + circleSz / 2, cy + circleSz / 2, th.textPrimary, true, true);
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
                          const ThemeColors& th, const AppItem* continueItem, bool isSuspended,
                          const std::string& clockStr, const std::string& assetsRoot) {
        GlassCache::drawBackdrop(r, th);
        renderClockPill(r, fontSm, th, clockStr);

        GlassCache::drawGlass(r, 12, 12, 210, 456, 28, false, th);
        drawText(r, fontMd, isSuspended ? "Continue" : "Recent", 117, 68, th.textPrimary, true, true);

        if (continueItem) {
            GlassCache::drawGlass(r, 44, 114, 146, 146, 24, true, th);
            const std::string& img = !continueItem->coverPath.empty() ? continueItem->coverPath : continueItem->iconPath;
            SDL_Texture* tex = texCache.get(r, img);
            if (tex) {
                SDL_Rect dst{54, 124, 126, 126};
                SDL_RenderCopy(r, tex, nullptr, &dst);
            }
            std::string title = continueItem->title;
            if (title.size() > 18) title = title.substr(0, 17) + ".";
            drawText(r, fontSm, title, 117, 290, th.textPrimary, true, true);
            drawText(r, fontSm, isSuspended ? "(A) Reanudar" : "(A) Abrir", 117, 316, th.focusBorder, true, true);
        } else {
            drawText(r, fontSm, "Sin juego activo", 117, 210, th.textMuted, true, true);
        }

        drawText(r, fontLg, "push \"FN\" to", 434, 174, th.textPrimary, true, true);
        GlassCache::drawGlass(r, 384, 214, 100, 100, 50, true, th);
        SDL_Texture* hTex = texCache.get(r, assetsRoot + "/icons/glyph_home.png");
        if (hTex) {
            SDL_Rect dst{406, 236, 56, 56};
            SDL_RenderCopy(r, hTex, nullptr, &dst);
        }
        drawText(r, fontSm, "o pulsa B para ir a Home", 434, 344, th.textMuted, true, true);
    }

    // 3DS/Switch-style prompt: "¿DESEAS SALIR DE [JUEGO]?" (Si con A, No con B)
    void renderSuspendPrompt(SDL_Renderer* r, TTF_Font* fontMd, TTF_Font* fontSm,
                             const ThemeColors& th, const std::string& activeTitle) {
        fillRoundedRect(r, 0, 0, 640, 480, 0, th.tintOverlay, 0.72f);
        GlassCache::drawGlass(r, 85, 130, 470, 220, 26, true, th);

        drawText(r, fontMd, "¿DESEAS SALIR DE " + activeTitle + "?", 320, 176, th.textPrimary, true, true);
        drawText(r, fontSm, "El juego actual esta pausado en segundo plano.", 320, 212, th.textMuted, true, true);

        GlassCache::drawGlass(r, 130, 260, 175, 46, 23, suspendBtnIdx == 0, th);
        drawText(r, fontSm, "(A) Si, salir", 217, 283, th.textPrimary, true, true);

        GlassCache::drawGlass(r, 335, 260, 175, 46, 23, suspendBtnIdx == 1, th);
        drawText(r, fontSm, "(B) No", 422, 283, th.textPrimary, true, true);
    }
};

} // namespace madora
