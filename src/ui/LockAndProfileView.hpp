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
        const int slideX = static_cast<int>((1.0f - t) * 24.0f * dir);
        const float stepAlpha = 0.25f + 0.75f * t;

        // Top bar pills matching Stitch primer_inicio_paso_*
        MadoraDesignEngine::drawPanel(r, 24, 14, 166, 26, 13, false, th);
        drawText(r, fontSm, "Configuración inicial", 107, 27, th.textPrimary, true, true);
        MadoraDesignEngine::drawPanel(r, 198, 14, 72, 26, 13, false, th);
        drawText(r, fontSm, "Madora", 234, 27, th.textMuted, true, true);

        // Centered 4-group step pills matching Stitch (1 Perfil · 2 Sistema · 3 Wi-Fi · 4 Favoritos)
        const int groupIdx = (oobeStep <= 3) ? 0 : ((oobeStep <= 7) ? 1 : ((oobeStep <= 9) ? 2 : 3));
        const char* groupNames[4] = {"Perfil", "Sistema", "Wi-Fi", "Favoritos"};
        const int pillW = 108, pillGap = 10, startPx = (640 - (4 * pillW + 3 * pillGap)) / 2;
        for (int g = 0; g < 4; ++g) {
            const int px = startPx + g * (pillW + pillGap);
            const bool done = g < groupIdx;
            const bool active = g == groupIdx;
            MadoraDesignEngine::drawPanel(r, px, 56, pillW, 28, 14, active, th);
            SDL_Color badgeCol = done ? SDL_Color{22, 163, 74, 255} : (active ? SDL_Color{47, 111, 237, 255} : th.cardBorder);
            fillRoundedRect(r, px + 8, 61, 18, 18, 9, badgeCol);
            drawText(r, fontSm, std::to_string(g + 1), px + 17, 70, {255, 255, 255, 255}, true, true);
            drawText(r, fontSm, groupNames[g], px + 64, 70, active ? th.textPrimary : th.textMuted, true, true);
        }

        // Centered floating Stitch card (544x314)
        const int cx = 48 + slideX, cy = 98, cw = 544, ch = 314;
        MadoraDesignEngine::drawPanel(r, cx, cy, cw, ch, 22, false, th, stepAlpha);
        if (oobeStep == OOBE_STEPS - 1) {
            SDL_Texture* wordmark = texCache.get(r, assetsRoot + "/icons/madora_wordmark.png");
            if (wordmark) { SDL_Rect dst{cx + cw - 72, cy + 16, 48, 48}; SDL_RenderCopy(r, wordmark, nullptr, &dst); }
            else drawMaterialIcon(r, iconFont, "celebration", cx + cw - 48, cy + 40, th.focusBorder, stepAlpha, 38);
        } else {
            drawMaterialIcon(r, iconFont, art[oobeStep], cx + cw - 48, cy + 40, th.focusBorder, stepAlpha, 38);
        }
        drawText(r, fontLg, titles[oobeStep], cx + 24, cy + 28, th.textPrimary, false, true, stepAlpha);
        drawTextWrapped(r, fontSm, details[oobeStep], cx + 24, cy + 56, cw - 110, 3, th.textMuted, stepAlpha);

        if (oobeStep == 1) {
            for (int i = 0; i < 6; ++i) {
                int x = cx + 28 + i * 82, y = cy + 124;
                MadoraDesignEngine::drawPanel(r, x, y, 72, 72, 18, i == oobeAvatarIndex, th, stepAlpha);
                SDL_Texture* avatar = texCache.getRounded(r, assetsRoot + "/avatars/" + avatars[i], 0.49f);
                if (avatar) {
                    SDL_SetTextureAlphaMod(avatar, static_cast<Uint8>(255 * stepAlpha));
                    SDL_Rect dst{x + 13, y + 13, 46, 46};
                    SDL_RenderCopy(r, avatar, nullptr, &dst);
                    SDL_SetTextureAlphaMod(avatar, 255);
                }
            }
            drawText(r, fontSm, "(Y) Subir foto  ·  (A) Elegir", cx + cw / 2, cy + 220, th.textMuted, true, true, stepAlpha);
        } else if (oobeStep == 2) {
            MadoraDesignEngine::drawPanel(r, cx + 24, cy + 134, cw - 48, 54, 16, true, th, stepAlpha);
            drawText(r, fontMd, "Nombre: " + (userName.empty() ? "Sin elegir" : userName) + "   (A) Editar", cx + 42, cy + 161, th.textPrimary, false, true, stepAlpha);
        } else if (oobeStep == 3) {
            MadoraDesignEngine::drawPanel(r, cx + 24, cy + 134, cw - 48, 54, 16, true, th, stepAlpha);
            drawText(r, fontMd, profileAge.empty() ? "Prefiero no indicarla" : profileAge, cx + 42, cy + 161, th.textPrimary, false, true, stepAlpha);
        } else if (oobeStep == 4) {
            MadoraDesignEngine::drawPanel(r, cx + 24, cy + 134, cw - 48, 54, 16, true, th, stepAlpha);
            drawText(r, fontMd, favoriteTitle.empty() ? "Elige con ◄ / ►" : "Favorito: " + favoriteTitle, cx + 42, cy + 161, th.textPrimary, false, true, stepAlpha);
        } else if (oobeStep == 5) {
            MadoraDesignEngine::drawPanel(r, cx + 24, cy + 134, 240, 56, 16, oobeChoice == 0, th, stepAlpha);
            drawText(r, fontMd, "Claro", cx + 144, cy + 162, th.textPrimary, true, true, stepAlpha);
            MadoraDesignEngine::drawPanel(r, cx + 280, cy + 134, 240, 56, 16, oobeChoice == 1, th, stepAlpha);
            drawText(r, fontMd, "Oscuro", cx + 400, cy + 162, th.textPrimary, true, true, stepAlpha);
        } else if (oobeStep == 6) {
            MadoraDesignEngine::drawPanel(r, cx + 24, cy + 134, 240, 56, 16, oobeChoice == 0, th, stepAlpha);
            drawText(r, fontMd, "Español", cx + 144, cy + 162, th.textPrimary, true, true, stepAlpha);
            MadoraDesignEngine::drawPanel(r, cx + 280, cy + 134, 240, 56, 16, oobeChoice == 1, th, stepAlpha);
            drawText(r, fontMd, "English", cx + 400, cy + 162, th.textPrimary, true, true, stepAlpha);
        } else if (oobeStep == 7) {
            static const char* zones[] = {"America/Bogota (UTC−5)", "America/Mexico_City", "America/Argentina/Buenos_Aires", "Europe/Madrid", "UTC"};
            MadoraDesignEngine::drawPanel(r, cx + 24, cy + 134, cw - 48, 54, 16, true, th, stepAlpha);
            drawText(r, fontMd, zones[oobeTimezoneIndex % 5], cx + 42, cy + 161, th.textPrimary, false, true, stepAlpha);
        } else if (oobeStep == 8) {
            MadoraDesignEngine::drawPanel(r, cx + 24, cy + 134, cw - 48, 54, 16, true, th, stepAlpha);
            drawText(r, fontMd, "Pulsa (A) para abrir Wi-Fi", cx + 42, cy + 161, th.textPrimary, false, true, stepAlpha);
        } else if (oobeStep == 9) {
            MadoraDesignEngine::drawPanel(r, cx + 24, cy + 134, cw - 48, 54, 16, true, th, stepAlpha);
            drawText(r, fontMd, oobeChoice ? "Buscar actualización de Madora" : "Abrir PortMaster", cx + 42, cy + 161, th.textPrimary, false, true, stepAlpha);
        } else if (oobeStep == 10 || oobeStep == 11) {
            MadoraDesignEngine::drawPanel(r, cx + 24, cy + 134, cw - 48, 50, 16, true, th, stepAlpha);
            drawText(r, fontSm, "Pulsa (A) para aceptar y continuar", cx + cw / 2, cy + 159, th.focusBorder, true, true, stepAlpha);
        } else if (oobeStep == 12) {
            MadoraDesignEngine::drawPanel(r, cx + 24, cy + 134, cw - 48, 56, 16, true, th, stepAlpha);
            drawText(r, fontMd, "¡Bienvenido, " + (userName.empty() ? std::string("jugador") : userName) + "!", cx + cw / 2, cy + 162, th.focusBorder, true, true, stepAlpha);
        }

        if (oobeStep == 3 || oobeStep == 5 || oobeStep == 6 || oobeStep == 7)
            drawText(r, fontSm, "◄ / ► Cambiar  ·  (A) Siguiente", cx + 24, cy + 216, th.textMuted, false, false, stepAlpha);
        else if (oobeStep == 4) drawText(r, fontSm, "◄ / ► Elegir  ·  (Y) Favorito  ·  (A) Siguiente", cx + 24, cy + 216, th.textMuted, false, false, stepAlpha);
        else if (oobeStep == 8) drawText(r, fontSm, "(A) Abrir Wi-Fi  ·  (Y) Omitir por ahora", cx + 24, cy + 216, th.textMuted, false, false, stepAlpha);
        else if (oobeStep == 9) drawText(r, fontSm, "◄ / ► Elegir  ·  (A) Abrir  ·  (Y) Continuar", cx + 24, cy + 216, th.textMuted, false, false, stepAlpha);

        fillRoundedRect(r, cx + 24, cy + 252, cw - 48, 1, 0, th.cardBorder, 0.45f * stepAlpha);
        MadoraDesignEngine::drawPanel(r, cx + 24, cy + 266, 128, 32, 16, false, th, stepAlpha);
        drawText(r, fontSm, "Atrás", cx + 88, cy + 282, th.textPrimary, true, true, stepAlpha);
        fillRoundedRect(r, cx + cw - 172, cy + 266, 148, 32, 16, {47, 111, 237, 255}, stepAlpha);
        drawText(r, fontSm, oobeStep == OOBE_STEPS - 1 ? "(A) Empezar" : "(A) Continuar", cx + cw - 98, cy + 282, {255, 255, 255, 255}, true, true, stepAlpha);

        // Unified Stitch footer
        const int stepCount = std::max(0, std::min(OOBE_STEPS, oobeStep + 1));
        MadoraDesignEngine::drawPanel(r, 24, 434, 80, 26, 13, false, th);
        drawText(r, fontSm, "MADORA", 64, 447, th.textPrimary, true, true);
        drawText(r, fontSm, "Paso " + std::to_string(stepCount) + " de " + std::to_string(OOBE_STEPS), 116, 447, th.textMuted, false, true);
        drawTextRight(r, fontSm, "(B) Atrás   ·   (A) Confirmar", 616, 447, th.textPrimary);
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

    // Stitch lock screen (pantalla_de_bloqueo_madora_640_480)
    void renderLockscreen(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm,
                          const ThemeColors& th, const std::vector<AppItem>& recommendations, bool isSuspended,
                          const std::string& activeUser, const std::string& avatarPath,
                          const std::string& clockStr, const std::string& assetsRoot,
                          const std::string& nowPlaying, int availableMemoryMb, SDL_Texture* wallpaperTex = nullptr,
                          SDL_Texture* pausedFrameTex = nullptr, const std::string& suspendedTitle = "",
                          float overlayAlpha = 1.0f, int distortionStyle = 0, int clockColor = 0,
                          int outlineStyle = 0, int continueScale = 100) {
        (void)distortionStyle; (void)outlineStyle; (void)continueScale; (void)availableMemoryMb; (void)assetsRoot;
        const float alpha = std::max(0.0f, std::min(1.0f, overlayAlpha));
        if (pausedFrameTex) {
            SDL_SetTextureAlphaMod(pausedFrameTex, 255);
            SDL_Rect full{0, 0, 640, 480}; SDL_RenderCopy(r, pausedFrameTex, nullptr, &full);
            fillRoundedRect(r, 0, 0, 640, 480, 0, th.tintOverlay, 0.68f * alpha);
        } else {
            MadoraDesignEngine::drawBackground(r, th, wallpaperTex);
        }
        if (alpha <= 0.02f) return;
        const float intro = easeOutCubic(anim.progress);
        const int rise = static_cast<int>((1.0f - intro) * 10.0f);

        // Top bar pills: [Bloqueado] [Madora]
        MadoraDesignEngine::drawPanel(r, 24, 14 + rise, 108, 26, 13, false, th, alpha);
        drawText(r, fontSm, "Bloqueado", 78, 27 + rise, th.textPrimary, true, true, alpha);
        MadoraDesignEngine::drawPanel(r, 140, 14 + rise, 74, 26, 13, false, th, alpha);
        drawText(r, fontSm, "Madora", 177, 27 + rise, th.textMuted, true, true, alpha);

        // Centered Hero Clock
        static const SDL_Color clockColors[] = {th.textPrimary, {47,111,237,255}, {177,197,255,255}, {22,163,74,255}, {248,249,252,255}};
        SDL_Color clockTint = clockColors[std::max(0, std::min(4, clockColor))];
        drawText(r, fontLg, clockStr, 320, 74 + rise, clockTint, true, true, alpha * intro);
        MadoraDesignEngine::drawPanel(r, 210, 98 + rise, 220, 26, 13, false, th, alpha * intro);
        drawText(r, fontSm, "Pulsa A para desbloquear", 320, 111 + rise, th.textMuted, true, true, alpha * intro);

        // Central Floating Card (520x166)
        const int cx = 60, cy = 140 + rise, cw = 520, ch = 166;
        MadoraDesignEngine::drawPanel(r, cx, cy, cw, ch, 22, false, th, alpha * intro);

        // Left subcard: Active Profile
        MadoraDesignEngine::drawPanel(r, cx + 14, cy + 14, 240, 74, 16, false, th, alpha * intro);
        SDL_Texture* avatar = avatarPath.empty() ? nullptr : texCache.getRounded(r, avatarPath, 0.49f);
        if (avatar) {
            SDL_Rect a{cx + 26, cy + 29, 44, 44};
            SDL_RenderCopy(r, avatar, nullptr, &a);
        } else {
            fillRoundedRect(r, cx + 26, cy + 29, 44, 44, 22, {47, 111, 237, 255}, alpha * intro);
            drawText(r, fontMd, activeUser.empty() ? "m" : activeUser.substr(0,1), cx + 48, cy + 51, {255,255,255,255}, true, true, alpha * intro);
        }
        drawText(r, fontMd, activeUser.empty() ? "Jugador 1" : activeUser, cx + 80, cy + 40, th.textPrimary, false, true, alpha * intro);
        drawText(r, fontSm, "(X) Cambiar perfil", cx + 80, cy + 62, th.textMuted, false, true, alpha * intro);

        // Right subcard: Suspended Game or Recommended
        std::string cardTitle = isSuspended ? (suspendedTitle.empty() ? "Juego suspendido" : suspendedTitle)
                                            : (!recommendations.empty() ? recommendations[0].title : "Listo para jugar");
        if (cardTitle.size() > 18) cardTitle = cardTitle.substr(0, 16) + "…";
        MadoraDesignEngine::drawPanel(r, cx + 266, cy + 14, 240, 74, 16, isSuspended && lockContinueSelected, th, alpha * intro);
        if (pausedFrameTex) {
            SDL_Rect thumb{cx + 278, cy + 29, 44, 44};
            SDL_RenderCopy(r, pausedFrameTex, nullptr, &thumb);
        } else if (!recommendations.empty() && !recommendations[0].coverPath.empty()) {
            SDL_Texture* cov = texCache.getRounded(r, recommendations[0].coverPath, 0.14f, 128);
            if (cov) { SDL_Rect thumb{cx + 278, cy + 29, 44, 44}; SDL_RenderCopy(r, cov, nullptr, &thumb); }
        }
        drawText(r, fontMd, cardTitle, cx + 332, cy + 40, th.textPrimary, false, true, alpha * intro);
        drawText(r, fontSm, isSuspended ? "Suspendido · (A) Seguir" : "Reciente · (A) Abrir",
                 cx + 332, cy + 62, isSuspended ? SDL_Color{22,163,74,255} : th.textMuted, false, true, alpha * intro);

        // 3 Quick-action pills inside card
        const char* quickLabels[3] = {"Vol: 100%", "Inicio: FN×2", "Ajustes: SELECT"};
        for (int q = 0; q < 3; ++q) {
            int qx = cx + 14 + q * 168;
            MadoraDesignEngine::drawPanel(r, qx, cy + 104, 156, 42, 16, false, th, alpha * intro);
            drawText(r, fontSm, quickLabels[q], qx + 78, cy + 125, th.textPrimary, true, true, alpha * intro);
        }

        // Primary blue Unlock / Continue pill button
        fillRoundedRect(r, 200, 330 + rise, 240, 42, 21, {47, 111, 237, 255}, alpha * intro);
        drawText(r, fontMd, isSuspended ? "(A) Reanudar juego" : "(A) Desbloquear consola",
                 320, 351 + rise, {255, 255, 255, 255}, true, true, alpha * intro);

        // Unified Stitch footer
        MadoraDesignEngine::drawPanel(r, 24, 434, 80, 26, 13, false, th, alpha);
        drawText(r, fontSm, "MADORA", 64, 447, th.textPrimary, true, true, alpha);
        drawTextRight(r, fontSm, "FN×2 Inicio  ·  X Perfil  ·  SELECT Ajustes", 616, 447, th.textMuted, alpha);
        if (!nowPlaying.empty()) drawText(r, fontSm, "♫ " + nowPlaying, 118, 447, th.textMuted, false, true, alpha);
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
