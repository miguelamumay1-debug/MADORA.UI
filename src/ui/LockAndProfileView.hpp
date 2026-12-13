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
    AnimValue profileScales[MAX_USERS + 1];
    static constexpr int OOBE_STEPS = 13;
    int oobeStep = 0;       // 0..12
    int previousOobeStep = 0;
    bool oobeInitialized = false;
    AnimValue oobeTransition;
    int oobeChoice = 0;     // Used for Language (0=ES,1=EN) & Theme (0=Light,1=Dark)
    int oobeAvatarIndex = 0;
    int oobeAgeIndex = 0;
    int oobeTimezoneIndex = 0;
    int oobeFavoriteCursor = 0;
    int selectedProfile = 0;
    int lockRecommendationIdx = 0;
    bool lockContinueSelected = true;
    int suspendBtnIdx = 0;  // 0 = Si (A), 1 = No (B)

    LockAndProfileView() {
        for (auto& scale : profileScales) { scale.snap(1.0f); scale.speed = 36.0f; }
        profileAnim.duration = 0.18f;
    }

    void setOobeStep(int step) {
        step = std::max(0, std::min(OOBE_STEPS - 1, step));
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
        oobeTransition.speed = 7.0f;
    }

    void updateOobe(float dt) { oobeTransition.update(dt); }

    void updateProfile(float dt) {
        profileAnim.update(dt);
        for (int i = 0; i <= MAX_USERS; ++i) {
            profileScales[i].target = i == selectedProfile ? 1.055f : 1.0f;
            profileScales[i].update(dt);
        }
    }

    static void renderClockPill(SDL_Renderer* r, TTF_Font* fontSm, const ThemeColors& th,
                                const std::string& clockStr, float alpha = 1.0f) {
        MadoraDesignEngine::drawPanel(r, 526, 12, 98, 34, 17, false, th, alpha);
        drawText(r, fontSm, clockStr, 575, 29, th.textPrimary, true, true, alpha);
    }

    // Guided first-run setup with compact matte panels and shared fade timing.
    void renderOobe(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm, TTF_Font* iconFont,
                    const ThemeColors& th, const std::string& clockStr, const std::string& assetsRoot,
                    const std::string& userName, const std::string& profileAge, const std::string& favoriteTitle) {
        MadoraDesignEngine::drawBackground(r, th);
        renderClockPill(r, fontSm, th, clockStr);
        static const char* titles[OOBE_STEPS] = {"Bienvenido a Madora", "Tu foto de perfil", "Tu nombre", "Sobre ti", "Juegos favoritos", "Pantalla de inicio", "Idioma", "Zona horaria", "Internet", "Paquetes y actualizaciones", "Términos de uso", "Uso de juegos y ports", "Todo listo"};
        static const char* details[OOBE_STEPS] = {"Vamos a preparar tu consola paso a paso.", "Elige una de las seis imágenes o carga una propia.", "Crea el nombre que aparecerá en tu perfil.", "Selecciona una edad aproximada; es opcional.", "Escoge un juego para guardarlo como favorito.", "Elige el aspecto de Madora.", "Selecciona el idioma de la interfaz.", "Elige tu zona horaria local.", "Configura la conexión Wi-Fi ahora o más tarde.", "Podrás instalar PortMaster y buscar actualizaciones desde Madora.", "Madora es una interfaz para tu consola. Úsala respetando las normas locales.", "Madora no incluye ROMs. Usa copias y archivos de juego que tengas derecho a utilizar.", "Que cada partida te regale un buen recuerdo. ¡Disfruta Madora!"};
        static const char* art[OOBE_STEPS] = {"home", "person", "person", "person", "sports_esports", "brightness_6", "language", "schedule", "wifi", "system_update", "policy", "videogame_asset", ""};
        static const char* avatars[6] = {"1F60A.png", "1F60E.png", "1F60D.png", "1F680.png", "1F3AE.png", "1F47E.png"};

        const float t = easeOutCubic(oobeTransition.current);
        const int dir = (oobeStep >= previousOobeStep) ? 1 : -1;
        const int slideX = static_cast<int>((1.0f - t) * 28.0f * dir);
        const float stepAlpha = 0.25f + 0.75f * t;

        const int stage = oobeStep <= 3 ? 0 : (oobeStep <= 7 ? 1 : (oobeStep == 8 ? 2 : 3));
        const char* stageLabels[] = {"1 Perfil", "2 Sistema", "3 Wi-Fi", "4 Favoritos"};
        drawText(r, fontSm, "CONFIGURACIÓN INICIAL", 28, 29, th.textMuted, false, true);
        for (int s = 0; s < 4; ++s) {
            const int x = 196 + s * 80;
            const bool active = s == stage;
            MadoraDesignEngine::drawChip(r, x, 46, 76, 24, active, th, stepAlpha);
            drawText(r, fontSm, stageLabels[s], x + 38, 58, active ? th.textPrimary : th.textMuted, true, true, stepAlpha);
        }

        // Left illustration rail
        MadoraDesignEngine::drawPanel(r, 28, 76, 184, 336, 26, false, th);
        fillRoundedRect(r, 56, 134, 128, 128, 32, th.focusGlow, 0.14f * stepAlpha);
        MadoraDesignEngine::drawPanel(r, 62, 140, 116, 116, 28, true, th, stepAlpha);
        if (oobeStep == OOBE_STEPS - 1) {
            SDL_Texture* wordmark = texCache.get(r, assetsRoot + "/icons/madora_wordmark.png");
            if (wordmark) { SDL_Rect dst{76, 154, 88, 88}; SDL_RenderCopy(r, wordmark, nullptr, &dst); }
            else drawMaterialIcon(r, iconFont, "celebration", 120, 198, th.focusBorder, stepAlpha, 76);
        } else drawMaterialIcon(r, iconFont, art[oobeStep], 120, 198, th.focusBorder, stepAlpha, 76);
        drawText(r, fontSm, "CONFIGURACIÓN", 120, 108, th.focusBorder, true, true);
        MadoraDesignEngine::drawPanel(r, 64, 354, 112, 32, 16, false, th);
        drawText(r, fontSm, "Paso " + std::to_string(stage + 1) + " de 4", 120, 370, th.textPrimary, true, true);

        // Right content panel with a short slide+fade per step
        MadoraDesignEngine::drawPanel(r, 228 + slideX, 76, 384, 336, 26, false, th, stepAlpha);
        drawText(r, fontLg, titles[oobeStep], 252 + slideX, 118, th.textPrimary, false, true, stepAlpha);
        drawTextWrapped(r, fontSm, details[oobeStep], 252 + slideX, 146, 336, 3, th.textMuted, stepAlpha);

        if (oobeStep == 1) {
            for (int i = 0; i < 6; ++i) {
                int x = 258 + slideX + (i % 3) * 102, y = 204 + (i / 3) * 74;
                MadoraDesignEngine::drawPanel(r, x, y, 78, 64, 18, i == oobeAvatarIndex, th, stepAlpha);
                SDL_Texture* avatar = texCache.getRounded(r, assetsRoot + "/avatars/" + avatars[i], 0.49f);
                if (avatar) {
                    SDL_SetTextureAlphaMod(avatar, static_cast<Uint8>(255 * stepAlpha));
                    SDL_Rect dst{x + 16, y + 6, 46, 46};
                    SDL_RenderCopy(r, avatar, nullptr, &dst);
                    SDL_SetTextureAlphaMod(avatar, 255);
                }
            }
            drawText(r, fontSm, "(Y) Subir foto  ·  (A) Elegir", 420 + slideX, 362, th.textMuted, true, true, stepAlpha);
        } else if (oobeStep == 2) {
            MadoraDesignEngine::drawPanel(r, 252 + slideX, 222, 336, 54, 18, true, th, stepAlpha);
            drawText(r, fontMd, "Nombre: " + (userName.empty() ? "Sin elegir" : userName) + "   (A) Editar", 268 + slideX, 249, th.textPrimary, false, true, stepAlpha);
        } else if (oobeStep == 3) {
            MadoraDesignEngine::drawPanel(r, 252 + slideX, 222, 336, 54, 18, true, th, stepAlpha);
            drawText(r, fontMd, profileAge.empty() ? "Prefiero no indicarla" : profileAge, 268 + slideX, 249, th.textPrimary, false, true, stepAlpha);
        } else if (oobeStep == 4) {
            MadoraDesignEngine::drawPanel(r, 252 + slideX, 222, 336, 54, 18, true, th, stepAlpha);
            drawText(r, fontMd, favoriteTitle.empty() ? "Elige con ← / →" : "Favorito: " + favoriteTitle, 268 + slideX, 249, th.textPrimary, false, true, stepAlpha);
        } else if (oobeStep == 5) {
            MadoraDesignEngine::drawPanel(r, 252 + slideX, 222, 160, 56, 18, oobeChoice == 0, th, stepAlpha);
            drawText(r, fontMd, "Claro", 332 + slideX, 250, th.textPrimary, true, true, stepAlpha);
            MadoraDesignEngine::drawPanel(r, 428 + slideX, 222, 160, 56, 18, oobeChoice == 1, th, stepAlpha);
            drawText(r, fontMd, "Oscuro", 508 + slideX, 250, th.textPrimary, true, true, stepAlpha);
        } else if (oobeStep == 6) {
            MadoraDesignEngine::drawPanel(r, 252 + slideX, 222, 160, 56, 18, oobeChoice == 0, th, stepAlpha);
            drawText(r, fontMd, "Español", 332 + slideX, 250, th.textPrimary, true, true, stepAlpha);
            MadoraDesignEngine::drawPanel(r, 428 + slideX, 222, 160, 56, 18, oobeChoice == 1, th, stepAlpha);
            drawText(r, fontMd, "English", 508 + slideX, 250, th.textPrimary, true, true, stepAlpha);
        } else if (oobeStep == 7) {
            static const char* zones[] = {"America/Bogota (UTC−5)", "America/Mexico_City", "America/Argentina/Buenos_Aires", "Europe/Madrid", "UTC"};
            MadoraDesignEngine::drawPanel(r, 252 + slideX, 222, 336, 54, 18, true, th, stepAlpha);
            drawText(r, fontMd, zones[oobeTimezoneIndex % 5], 268 + slideX, 249, th.textPrimary, false, true, stepAlpha);
        } else if (oobeStep == 8) {
            MadoraDesignEngine::drawPanel(r, 252 + slideX, 222, 336, 54, 18, true, th, stepAlpha);
            drawText(r, fontMd, "Pulsa (A) para abrir Wi-Fi", 268 + slideX, 249, th.textPrimary, false, true, stepAlpha);
        } else if (oobeStep == 9) {
            MadoraDesignEngine::drawPanel(r, 252 + slideX, 222, 336, 54, 18, true, th, stepAlpha);
            drawText(r, fontMd, oobeChoice ? "Buscar actualización de Madora" : "Abrir PortMaster", 268 + slideX, 249, th.textPrimary, false, true, stepAlpha);
        } else if (oobeStep == 10 || oobeStep == 11) {
            MadoraDesignEngine::drawPanel(r, 252 + slideX, 228, 336, 48, 18, true, th, stepAlpha);
            drawText(r, fontSm, "Pulsa (A) para aceptar y continuar", 420 + slideX, 252, th.focusBorder, true, true, stepAlpha);
        } else if (oobeStep == 12) {
            MadoraDesignEngine::drawPanel(r, 252 + slideX, 222, 336, 56, 18, true, th, stepAlpha);
            drawText(r, fontMd, "¡Bienvenido, " + (userName.empty() ? std::string("jugador") : userName) + "!", 420 + slideX, 250, th.focusBorder, true, true, stepAlpha);
        }

        if (oobeStep == 3 || oobeStep == 5 || oobeStep == 6 || oobeStep == 7)
            drawText(r, fontSm, "◄ / ► Cambiar  ·  (A) Siguiente", 252 + slideX, 304, th.textMuted, false, false, stepAlpha);
        else if (oobeStep == 4) drawText(r, fontSm, "◄ / ► Elegir  ·  (Y) Favorito  ·  (A) Siguiente", 252 + slideX, 304, th.textMuted, false, false, stepAlpha);
        else if (oobeStep == 8) drawText(r, fontSm, "(A) Abrir Wi-Fi  ·  (Y) Saltar por ahora", 252 + slideX, 304, th.textMuted, false, false, stepAlpha);
        else if (oobeStep == 9) drawText(r, fontSm, "◄ / ► Elegir  ·  (A) Abrir  ·  (Y) Continuar", 252 + slideX, 304, th.textMuted, false, false, stepAlpha);

        MadoraDesignEngine::drawPanel(r, 252 + slideX, 366, 152, 32, 16, false, th, stepAlpha);
        drawText(r, fontSm, "(B) Atrás", 328 + slideX, 382, th.textMuted, true, true, stepAlpha);
        MadoraDesignEngine::drawPanel(r, 436 + slideX, 366, 152, 32, 16, true, th, stepAlpha);
        drawText(r, fontSm, oobeStep == OOBE_STEPS - 1 ? "(A) Empezar" : "(A) Siguiente", 512 + slideX, 382, th.focusBorder, true, true, stepAlpha);
    }

    // 14.png: Multi-user profile selector (up to 9 users + "+" button)
    void renderProfiles(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm,
                        const ThemeColors& th, const std::vector<std::string>& users,
                        const std::unordered_map<std::string, std::string>& avatarPaths,
                        const std::string& clockStr) {
        (void)fontMd;
        MadoraDesignEngine::drawBackground(r, th);
        renderClockPill(r, fontSm, th, clockStr);

        const float intro = easeOutCubic(profileAnim.progress);
        drawText(r, fontLg, "¿Quién usa Madora?", 320, 78, th.textPrimary, true, true, intro);
        drawText(r, fontSm, "Elige un perfil para cargar sus juegos y ajustes", 320, 108, th.textMuted, true, true, intro);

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
            int baseX = startX + col * (circleSz + gapX);
            int baseY = startY + row * (circleSz + gapY);
            const float scale = i < MAX_USERS + 1 ? profileScales[i].current : 1.0f;
            const int drawSz = static_cast<int>(circleSz * scale);
            int cx = baseX - (drawSz - circleSz) / 2;
            int cy = baseY - (drawSz - circleSz) / 2;

            bool sel = (i == selectedProfile);
            MadoraDesignEngine::drawPanel(r, cx, cy, drawSz, drawSz, drawSz / 2, sel, th, intro);
            if (i < (int)users.size()) {
                SDL_Texture* avatar = nullptr;
                auto avatarIt = avatarPaths.find(users[i]);
                if (avatarIt != avatarPaths.end()) avatar = texCache.getRounded(r, avatarIt->second, 0.49f);
                if (avatar) {
                    SDL_SetTextureAlphaMod(avatar, static_cast<Uint8>(255 * intro));
                    int inset = drawSz / 7;
                    SDL_Rect dst{cx + inset, cy + inset, drawSz - inset * 2, drawSz - inset * 2};
                    SDL_RenderCopy(r, avatar, nullptr, &dst);
                    SDL_SetTextureAlphaMod(avatar, 255);
                } else {
                    std::string initial = users[i].empty() ? "m" : users[i].substr(0, 1);
                    drawText(r, fontLg, initial, cx + drawSz / 2, cy + drawSz / 2, th.textPrimary, true, true, intro);
                }
                drawText(r, fontSm, users[i], cx + drawSz / 2, cy + drawSz + 15,
                         sel ? th.textPrimary : th.textMuted, true, true, intro);
            } else {
                drawText(r, fontLg, "+", cx + drawSz / 2, cy + drawSz / 2, th.textPrimary, true, true, intro);
                drawText(r, fontSm, "Nuevo", cx + drawSz / 2, cy + drawSz + 15,
                         sel ? th.textPrimary : th.textMuted, true, true, intro);
            }
        }
    }

    // Stitch lock screen: quiet dark canvas, large clock and compact controls.
    void renderLockscreen(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm,
                          const ThemeColors& th, const std::vector<AppItem>& recommendations, bool isSuspended,
                          const std::string& activeUser, const std::string& avatarPath,
                          const std::string& clockStr, const std::string& assetsRoot,
                          const std::string& nowPlaying, int availableMemoryMb, SDL_Texture* wallpaperTex = nullptr,
                          SDL_Texture* pausedFrameTex = nullptr, const std::string& suspendedTitle = "",
                          float overlayAlpha = 1.0f, int distortionStyle = 0, int clockColor = 0,
                          int outlineStyle = 0, int continueScale = 100) {
        (void)distortionStyle; (void)outlineStyle;
        (void)continueScale;
        const float alpha = std::max(0.0f, std::min(1.0f, overlayAlpha));
        if (pausedFrameTex) {
            SDL_SetTextureAlphaMod(pausedFrameTex, 255);
            SDL_Rect full{0, 0, 640, 480}; SDL_RenderCopy(r, pausedFrameTex, nullptr, &full);
            fillRoundedRect(r, 0, 0, 640, 480, 0, {12, 16, 24, 255}, 0.78f * alpha);
        } else MadoraDesignEngine::drawBackground(r, th, wallpaperTex);
        if (alpha <= 0.02f) return;
        const float intro = easeOutCubic(anim.progress);
        const int rise = static_cast<int>((1.0f - intro) * 10.0f);
        static const SDL_Color clockColors[] = {{234,240,248,255},{85,172,255,255},{171,151,255,255},{105,208,171,255},{248,249,252,255}};
        SDL_Color clockTint = clockColors[std::max(0, std::min(4, clockColor))];
        drawText(r, fontSm, "BLOQUEADO  ·  MADORA", 32, 24 + rise, th.textMuted, false, true, alpha * intro);
        drawText(r, fontLg, clockStr, 32, 82 + rise, clockTint, false, true, alpha * intro);
        drawText(r, fontMd, "Desbloquea para continuar", 34, 112 + rise, th.textMuted, false, true, alpha * intro);

        MadoraDesignEngine::drawPanel(r, 32, 140 + rise, 330, 82, 18, false, th, alpha,
                             SDL_Color{th.bgTop.r < 128 ? 28 : 242, th.bgTop.g < 128 ? 34 : 246, th.bgTop.b < 128 ? 46 : 250, 255});
        SDL_Texture* avatar = avatarPath.empty() ? nullptr : texCache.getRounded(r, avatarPath, 0.49f);
        if (avatar) { SDL_Rect a{46, 154 + rise, 54, 54}; SDL_RenderCopy(r, avatar, nullptr, &a); }
        else drawText(r, fontMd, activeUser.empty() ? "m" : activeUser.substr(0,1), 73, 181 + rise, th.textPrimary, true, true, alpha);
        drawText(r, fontMd, activeUser.empty() ? "Jugador 1" : activeUser, 116, 168 + rise, th.textPrimary, false, true, alpha);
        drawText(r, fontSm, "Perfil local  ·  Cambiar perfil", 116, 194 + rise, th.textMuted, false, true, alpha);

        if (isSuspended) {
            MadoraDesignEngine::drawPanel(r, 32, 236 + rise, 330, 92, 18, lockContinueSelected, th, alpha);
            drawText(r, fontSm, "SESIÓN EN PAUSA", 50, 258 + rise, th.textMuted, false, true, alpha);
            std::string title = suspendedTitle.empty() ? "Juego suspendido" : suspendedTitle;
            if (title.size() > 28) title = title.substr(0, 26) + "…";
            drawText(r, fontMd, title, 50, 285 + rise, th.textPrimary, false, true, alpha);
            drawText(r, fontSm, "A  Reanudar", 50, 310 + rise, th.focusBorder, false, true, alpha);
        }

        drawText(r, fontMd, "Para ti", 390, 145 + rise, th.textMuted, false, true, alpha);
        const int maxRecommendations = availableMemoryMb >= 0 && availableMemoryMb < 192 ? 2 : 3;
        for (int i = 0; i < static_cast<int>(recommendations.size()) && i < maxRecommendations; ++i) {
            const int y = 172 + i * 58 + rise;
            const bool selected = (!isSuspended || !lockContinueSelected) && i == lockRecommendationIdx;
            MadoraDesignEngine::drawPanel(r, 384, y, 224, 50, 16, selected, th, alpha);
            const auto& item = recommendations[i];
            const std::string& path = !item.coverPath.empty() ? item.coverPath : item.iconPath;
            SDL_Texture* cover = path.empty() ? nullptr : texCache.getRounded(r, path, 0.12f, 256);
            if (cover) { SDL_Rect d{392, y + 4, 42, 42}; SDL_RenderCopy(r, cover, nullptr, &d); }
            std::string label = item.title.size() > 20 ? item.title.substr(0,18) + "…" : item.title;
            drawText(r, fontMd, label, 444, y + 18, th.textPrimary, false, true, alpha);
            drawText(r, fontSm, item.kind == ItemKind::PortGame ? "Port" : "Juego", 444, y + 37, th.textMuted, false, true, alpha);
        }

        MadoraDesignEngine::drawPanel(r, 32, 356, 576, 54, 14, false, th, alpha);
        drawText(r, fontSm, "A  Desbloquear", 52, 383, th.focusBorder, false, true, alpha);
        drawText(r, fontSm, "X  Perfil", 224, 383, th.textPrimary, false, true, alpha);
        drawText(r, fontSm, "SELECT  Ajustes", 340, 383, th.textPrimary, false, true, alpha);
        drawText(r, fontSm, "POWER  Suspender", 492, 383, th.textMuted, false, true, alpha);
        if (!nowPlaying.empty()) drawText(r, fontSm, "♫  " + nowPlaying, 32, 446, th.textMuted, false, true, alpha);
        (void)assetsRoot;
    }

    // 3DS/Switch-style prompt: "¿DESEAS SALIR DE [JUEGO]?" (Si con A, No con B)
    void renderSuspendPrompt(SDL_Renderer* r, TTF_Font* fontMd, TTF_Font* fontSm,
                             const ThemeColors& th, const std::string& activeTitle, int availableMemoryMb) {
        fillRoundedRect(r, 0, 0, 640, 480, 0, th.tintOverlay, 0.72f);
        MadoraDesignEngine::drawPanel(r, 85, 130, 470, 220, 26, true, th);

        drawText(r, fontMd, "¿DESEAS SALIR DE " + activeTitle + "?", 320, 176, th.textPrimary, true, true);
        drawText(r, fontSm, "El juego está pausado y ocupa RAM.", 320, 212, th.textMuted, true, true);
        drawText(r, fontSm, availableMemoryMb >= 0 ? "RAM libre: " + std::to_string(availableMemoryMb) + " MB · cerrarlo libera memoria" : "Cerrarlo libera su memoria",
                 320, 234, th.textMuted, true, true);

        MadoraDesignEngine::drawPanel(r, 130, 260, 175, 46, 23, suspendBtnIdx == 0, th);
        drawText(r, fontSm, "(A) Cerrar y abrir nuevo", 217, 283, th.textPrimary, true, true);

        MadoraDesignEngine::drawPanel(r, 335, 260, 175, 46, 23, suspendBtnIdx == 1, th);
        drawText(r, fontSm, "(B) No", 422, 283, th.textPrimary, true, true);
    }
};

} // namespace madora
