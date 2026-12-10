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
        profileAnim.duration = 0.21f;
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
        oobeTransition.speed = 9.0f;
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
        UiSurface::drawPanel(r, 526, 12, 98, 34, 17, false, th, alpha);
        drawText(r, fontSm, clockStr, 575, 29, th.textPrimary, true, true, alpha);
    }

    // Guided first-run setup with compact matte panels and shared fade timing.
    void renderOobe(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm,
                    const ThemeColors& th, const std::string& clockStr, const std::string& assetsRoot,
                    const std::string& userName, const std::string& profileAge, const std::string& favoriteTitle) {
        UiSurface::drawBackground(r, th);
        renderClockPill(r, fontSm, th, clockStr);
        static const char* titles[OOBE_STEPS] = {"Bienvenido a Madora", "Tu foto de perfil", "Tu nombre", "Sobre ti", "Juegos favoritos", "Pantalla de inicio", "Idioma", "Zona horaria", "Internet", "Paquetes y actualizaciones", "Términos de uso", "Uso de juegos y ports", "Todo listo"};
        static const char* details[OOBE_STEPS] = {"Vamos a preparar tu consola paso a paso.", "Elige una de las seis imágenes o carga una propia.", "Crea el nombre que aparecerá en tu perfil.", "Selecciona una edad aproximada; es opcional.", "Escoge un juego para guardarlo como favorito.", "Elige el aspecto de Madora.", "Selecciona el idioma de la interfaz.", "Elige tu zona horaria local.", "Configura la conexión Wi-Fi ahora o más tarde.", "Podrás instalar PortMaster y buscar actualizaciones desde Madora.", "Madora es una interfaz para tu consola. Úsala respetando las normas locales.", "Madora no incluye ROMs. Usa copias y archivos de juego que tengas derecho a utilizar.", "Que cada partida te regale un buen recuerdo. ¡Disfruta Madora!"};
        static const char* art[OOBE_STEPS] = {"glyph_home.png", "icon_profile.png", "icon_profile.png", "icon_profile.png", "glyph_emulators.png", "glyph_home.png", "glyph_settings.png", "glyph_settings.png", "glyph_settings.png", "glyph_store.png", "glyph_settings.png", "glyph_ports.png", "madora_wordmark.png"};
        static const char* avatars[6] = {"1F60A.png", "1F60E.png", "1F60D.png", "1F680.png", "1F3AE.png", "1F47E.png"};

        const float t = easeOutCubic(oobeTransition.current);
        const int dir = (oobeStep >= previousOobeStep) ? 1 : -1;
        const int slideX = static_cast<int>((1.0f - t) * 28.0f * dir);
        const float stepAlpha = 0.25f + 0.75f * t;

        const int stepCount = std::max(0, std::min(OOBE_STEPS, oobeStep + 1));
        drawText(r, fontSm, std::to_string(stepCount) + " / " + std::to_string(OOBE_STEPS), 575, 54, th.textMuted, true, true);
        for (int s = 0; s < OOBE_STEPS; ++s) {
            const bool cur = (s == oobeStep);
            const bool done = (s < oobeStep);
            SDL_Color barCol = cur ? th.focusBorder : (done ? th.focusGlow : th.cardBorder);
            fillRoundedRect(r, 28 + s * 37, 26, cur ? 32 : 28, cur ? 6 : 4, 3, barCol, cur ? 1.0f : (done ? 0.85f : 0.45f));
        }

        // Left illustration rail
        UiSurface::drawPanel(r, 28, 76, 184, 336, 26, false, th);
        fillRoundedRect(r, 56, 134, 128, 128, 32, th.focusGlow, 0.14f * stepAlpha);
        UiSurface::drawPanel(r, 62, 140, 116, 116, 28, true, th, stepAlpha);
        const std::string artPath = assetsRoot + "/icons/" + std::string(art[oobeStep]);
        SDL_Texture* illustration = texCache.get(r, artPath);
        if (!illustration) illustration = texCache.get(r, assetsRoot + "/icons/glyph_home.png");
        if (illustration) {
            SDL_SetTextureAlphaMod(illustration, static_cast<Uint8>(255 * stepAlpha));
            SDL_Rect dst{76, 154, 88, 88};
            SDL_RenderCopy(r, illustration, nullptr, &dst);
            SDL_SetTextureAlphaMod(illustration, 255);
        }
        drawText(r, fontSm, "CONFIGURACIÓN", 120, 108, th.focusBorder, true, true);
        UiSurface::drawPanel(r, 64, 354, 112, 32, 16, false, th);
        drawText(r, fontSm, "Paso " + std::to_string(stepCount) + " de " + std::to_string(OOBE_STEPS), 120, 370, th.textPrimary, true, true);

        // Right content panel with a short slide+fade per step
        UiSurface::drawPanel(r, 228 + slideX, 76, 384, 336, 26, false, th, stepAlpha);
        drawText(r, fontLg, titles[oobeStep], 252 + slideX, 118, th.textPrimary, false, true, stepAlpha);
        drawTextWrapped(r, fontSm, details[oobeStep], 252 + slideX, 146, 336, 3, th.textMuted, stepAlpha);

        if (oobeStep == 1) {
            for (int i = 0; i < 6; ++i) {
                int x = 258 + slideX + (i % 3) * 102, y = 204 + (i / 3) * 74;
                UiSurface::drawPanel(r, x, y, 78, 64, 18, i == oobeAvatarIndex, th, stepAlpha);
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
            UiSurface::drawPanel(r, 252 + slideX, 222, 336, 54, 18, true, th, stepAlpha);
            drawText(r, fontMd, "Nombre: " + (userName.empty() ? "Sin elegir" : userName) + "   (A) Editar", 268 + slideX, 249, th.textPrimary, false, true, stepAlpha);
        } else if (oobeStep == 3) {
            UiSurface::drawPanel(r, 252 + slideX, 222, 336, 54, 18, true, th, stepAlpha);
            drawText(r, fontMd, profileAge.empty() ? "Prefiero no indicarla" : profileAge, 268 + slideX, 249, th.textPrimary, false, true, stepAlpha);
        } else if (oobeStep == 4) {
            UiSurface::drawPanel(r, 252 + slideX, 222, 336, 54, 18, true, th, stepAlpha);
            drawText(r, fontMd, favoriteTitle.empty() ? "Elige con ← / →" : "Favorito: " + favoriteTitle, 268 + slideX, 249, th.textPrimary, false, true, stepAlpha);
        } else if (oobeStep == 5) {
            UiSurface::drawPanel(r, 252 + slideX, 222, 160, 56, 18, oobeChoice == 0, th, stepAlpha);
            drawText(r, fontMd, "Claro", 332 + slideX, 250, th.textPrimary, true, true, stepAlpha);
            UiSurface::drawPanel(r, 428 + slideX, 222, 160, 56, 18, oobeChoice == 1, th, stepAlpha);
            drawText(r, fontMd, "Oscuro", 508 + slideX, 250, th.textPrimary, true, true, stepAlpha);
        } else if (oobeStep == 6) {
            UiSurface::drawPanel(r, 252 + slideX, 222, 160, 56, 18, oobeChoice == 0, th, stepAlpha);
            drawText(r, fontMd, "Español", 332 + slideX, 250, th.textPrimary, true, true, stepAlpha);
            UiSurface::drawPanel(r, 428 + slideX, 222, 160, 56, 18, oobeChoice == 1, th, stepAlpha);
            drawText(r, fontMd, "English", 508 + slideX, 250, th.textPrimary, true, true, stepAlpha);
        } else if (oobeStep == 7) {
            static const char* zones[] = {"America/Bogota (UTC−5)", "America/Mexico_City", "America/Argentina/Buenos_Aires", "Europe/Madrid", "UTC"};
            UiSurface::drawPanel(r, 252 + slideX, 222, 336, 54, 18, true, th, stepAlpha);
            drawText(r, fontMd, zones[oobeTimezoneIndex % 5], 268 + slideX, 249, th.textPrimary, false, true, stepAlpha);
        } else if (oobeStep == 8) {
            UiSurface::drawPanel(r, 252 + slideX, 222, 336, 54, 18, true, th, stepAlpha);
            drawText(r, fontMd, "Pulsa (A) para abrir Wi-Fi", 268 + slideX, 249, th.textPrimary, false, true, stepAlpha);
        } else if (oobeStep == 9) {
            UiSurface::drawPanel(r, 252 + slideX, 222, 336, 54, 18, true, th, stepAlpha);
            drawText(r, fontMd, oobeChoice ? "Buscar actualización de Madora" : "Abrir PortMaster", 268 + slideX, 249, th.textPrimary, false, true, stepAlpha);
        } else if (oobeStep == 10 || oobeStep == 11) {
            UiSurface::drawPanel(r, 252 + slideX, 228, 336, 48, 18, true, th, stepAlpha);
            drawText(r, fontSm, "Pulsa (A) para aceptar y continuar", 420 + slideX, 252, th.focusBorder, true, true, stepAlpha);
        } else if (oobeStep == 12) {
            UiSurface::drawPanel(r, 252 + slideX, 222, 336, 56, 18, true, th, stepAlpha);
            drawText(r, fontMd, "¡Bienvenido, " + (userName.empty() ? std::string("jugador") : userName) + "!", 420 + slideX, 250, th.focusBorder, true, true, stepAlpha);
        }

        if (oobeStep == 3 || oobeStep == 5 || oobeStep == 6 || oobeStep == 7)
            drawText(r, fontSm, "◄ / ► Cambiar  ·  (A) Siguiente", 252 + slideX, 304, th.textMuted, false, false, stepAlpha);
        else if (oobeStep == 4) drawText(r, fontSm, "◄ / ► Elegir  ·  (Y) Favorito  ·  (A) Siguiente", 252 + slideX, 304, th.textMuted, false, false, stepAlpha);
        else if (oobeStep == 8) drawText(r, fontSm, "(A) Abrir Wi-Fi  ·  (Y) Saltar por ahora", 252 + slideX, 304, th.textMuted, false, false, stepAlpha);
        else if (oobeStep == 9) drawText(r, fontSm, "◄ / ► Elegir  ·  (A) Abrir  ·  (Y) Continuar", 252 + slideX, 304, th.textMuted, false, false, stepAlpha);

        UiSurface::drawPanel(r, 252 + slideX, 366, 152, 32, 16, false, th, stepAlpha);
        drawText(r, fontSm, "(B) Atrás", 328 + slideX, 382, th.textMuted, true, true, stepAlpha);
        UiSurface::drawPanel(r, 436 + slideX, 366, 152, 32, 16, true, th, stepAlpha);
        drawText(r, fontSm, oobeStep == OOBE_STEPS - 1 ? "(A) Empezar" : "(A) Siguiente", 512 + slideX, 382, th.focusBorder, true, true, stepAlpha);
    }

    // 14.png: Multi-user profile selector (up to 9 users + "+" button)
    void renderProfiles(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm,
                        const ThemeColors& th, const std::vector<std::string>& users,
                        const std::unordered_map<std::string, std::string>& avatarPaths,
                        const std::string& clockStr) {
        (void)fontMd;
        UiSurface::drawBackground(r, th);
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
            UiSurface::drawPanel(r, cx, cy, drawSz, drawSz, drawSz / 2, sel, th, intro);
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

    // Minimal lock screen inspired by the supplied graph-paper reference.
    void renderLockscreen(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm,
                          const ThemeColors& th, const std::vector<AppItem>& recommendations, bool isSuspended,
                          const std::string& activeUser, const std::string& avatarPath,
                          const std::string& clockStr, const std::string& assetsRoot,
                          const std::string& nowPlaying, int availableMemoryMb, SDL_Texture* wallpaperTex = nullptr,
                          SDL_Texture* pausedFrameTex = nullptr, const std::string& suspendedTitle = "",
                          float overlayAlpha = 1.0f, int distortionStyle = 0, int clockColor = 0,
                          int outlineStyle = 0, int continueScale = 100) {
        (void)activeUser; (void)avatarPath; (void)availableMemoryMb;
        const float alpha = std::max(0.0f, std::min(1.0f, overlayAlpha));
        SDL_Texture* art = nullptr;
        if (!isSuspended && lockRecommendationIdx >= 0 && lockRecommendationIdx < static_cast<int>(recommendations.size())) {
            const auto& selected = recommendations[lockRecommendationIdx];
            if (!selected.bgPath.empty()) art = texCache.get(r, selected.bgPath);
            else if (!selected.coverPath.empty()) art = texCache.get(r, selected.coverPath);
        }
        if (pausedFrameTex) {
            // Render the captured paused game frame at full opacity first so
            // fading the lockscreen in/out never flashes black or flickers.
            SDL_SetTextureAlphaMod(pausedFrameTex, 255);
            SDL_Rect full{0, 0, 640, 480};
            SDL_RenderCopy(r, pausedFrameTex, nullptr, &full);
            fillRoundedRect(r, 0, 0, 640, 480, 0, th.tintOverlay, 0.30f * alpha);
        } else {
            if (!art) art = wallpaperTex;
            UiSurface::drawBackground(r, th, art);
            if (art) {
                SDL_SetTextureAlphaMod(art, static_cast<Uint8>(36.0f * alpha));
                SDL_Rect blur1{-8, -6, 656, 492};
                SDL_RenderCopy(r, art, nullptr, &blur1);
                fillRoundedRect(r, 0, 0, 640, 480, 0, {235, 242, 248, 255}, 0.12f * alpha);
                SDL_SetTextureAlphaMod(art, 255);
            }
        }
        if (alpha <= 0.02f) return;

        // Fine graph-paper grid and a subtle warm white veil, matching the reference.
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r, 95, 125, 150, static_cast<Uint8>(54.0f * alpha));
        for (int x = 0; x <= 640; x += 20) SDL_RenderDrawLine(r, x, 0, x, 480);
        for (int y = 0; y <= 480; y += 20) SDL_RenderDrawLine(r, 0, y, 640, y);
        static const SDL_Color clockColors[] = {{25, 36, 48, 255}, {45, 118, 188, 255}, {132, 105, 190, 255}, {64, 150, 125, 255}, {246, 249, 252, 255}};
        const SDL_Color clockTint = clockColors[std::max(0, std::min(4, clockColor))];
        const std::string clockText = distortionStyle == 3 ? "" : clockStr;
        if (distortionStyle == 3) {
            SDL_Rect frame{34, 42, 272, 88};
            SDL_SetRenderDrawColor(r, clockTint.r, clockTint.g, clockTint.b, static_cast<Uint8>(150 * alpha));
            SDL_RenderDrawRect(r, &frame);
            drawText(r, fontLg, clockStr, 46, 61, clockTint, false, true);
        } else {
            if (outlineStyle > 0) {
                const int radius = outlineStyle == 1 ? 1 : 2;
                const SDL_Color outline = outlineStyle == 1 ? SDL_Color{255,255,255,255} : SDL_Color{24,35,48,255};
                const int offsets[][2] = {{-1,0},{1,0},{0,-1},{0,1},{-1,-1},{1,-1},{-1,1},{1,1}};
                const int count = outlineStyle == 1 ? 4 : 8;
                for (int i = 0; i < count; ++i)
                    drawText(r, fontLg, clockText, 42 + offsets[i][0] * radius, 56 + offsets[i][1] * radius, outline, false, true, 0.58f * alpha);
            }
            if (distortionStyle == 1) {
                drawText(r, fontLg, clockText, 39, 56, {140, 180, 204, 255}, false, true, 0.36f * alpha);
                drawText(r, fontLg, clockText, 45, 56, {255, 255, 255, 255}, false, true, 0.34f * alpha);
            } else if (distortionStyle == 2) {
                drawText(r, fontLg, clockText, 47, 50, clockTint, false, true, 0.38f * alpha);
            }
            drawText(r, fontLg, clockText, 42, 56, clockTint, false, true, alpha);
        }

        // Three-panel handheld outline, softly revealed with the lockscreen.
        const float intro = easeOutCubic(anim.progress);
        const int rise = static_cast<int>((1.0f - intro) * 24.0f);
        const Uint8 lineAlpha = static_cast<Uint8>(alpha * intro * (outlineStyle == 2 ? 210 : 135));
        SDL_SetRenderDrawColor(r, clockTint.r, clockTint.g, clockTint.b, lineAlpha);
        const int skew = distortionStyle == 2 ? 12 : (distortionStyle == 1 ? 4 : 0);
        SDL_Point leftWing[] = {{184-skew,165+rise},{222-skew,132+rise},{248,143+rise},{248,341+rise},{211-skew,322+rise},{184-skew,298+rise},{184-skew,165+rise}};
        SDL_Point rightWing[] = {{392,143+rise},{418+skew,132+rise},{456+skew,165+rise},{456+skew,298+rise},{429+skew,322+rise},{392,341+rise},{392,143+rise}};
        SDL_RenderDrawLines(r, leftWing, 7);
        SDL_RenderDrawLines(r, rightWing, 7);
        SDL_Rect centerScreen{258, 134 + rise, 124, 216};
        SDL_RenderDrawRect(r, &centerScreen);
        SDL_Rect innerScreen{269, 149 + rise, 102, 185};
        SDL_RenderDrawRect(r, &innerScreen);
        SDL_RenderDrawLine(r, 190 - skew, 222 + rise, 238, 200 + rise);
        SDL_RenderDrawLine(r, 400, 200 + rise, 450 + skew, 222 + rise);

        if (isSuspended) {
            const bool contSel = lockContinueSelected || recommendations.empty();
            const float size = std::max(0.75f, std::min(1.30f, continueScale / 100.0f));
            const int cardW = static_cast<int>(364 * size), cardH = static_cast<int>(64 * size);
            const int cardX = 42, cardY = 338 + (64 - cardH) / 2;
            UiSurface::drawPanel(r, cardX, cardY, cardW, cardH, 22, contSel, th);
            std::string title = suspendedTitle.empty() ? "Juego suspendido" : suspendedTitle;
            if (title.size() > 24) title = title.substr(0, 22) + "…";
            drawText(r, fontMd, "Continuar", cardX + 22, cardY + cardH / 2 - 8, th.textPrimary, false, true);
            drawText(r, fontSm, title, cardX + 22, cardY + cardH / 2 + 13, th.textMuted, false, true);
            drawText(r, fontSm, "(A) Reanudar", cardX + cardW - 64, cardY + cardH / 2, th.focusBorder, true, true);
        }

        // Recommendations stay in a vertical rail on the right.
        if (!recommendations.empty()) {
            drawText(r, fontSm, "JUEGOS", 518, 64, th.textMuted, true, true);
            for (int i = 0; i < static_cast<int>(recommendations.size()) && i < 4; ++i) {
                int y = 86 + i * 82;
                bool selected = (!isSuspended || !lockContinueSelected) && (i == lockRecommendationIdx);
                UiSurface::drawPanel(r, 452, y, 164, 70, 18, selected, th);
                const auto& item = recommendations[i];
                const std::string& p = !item.coverPath.empty() ? item.coverPath : item.iconPath;
                SDL_Texture* icon = p.empty() ? nullptr : texCache.getRounded(r, p, 0.18f);
                if (icon) { SDL_Rect dst{460, y + 8, 54, 54}; SDL_RenderCopy(r, icon, nullptr, &dst); }
                std::string title = item.title.size() > 12 ? item.title.substr(0, 10) + "…" : item.title;
                drawText(r, fontSm, title, 522, y + 20, th.textPrimary, true, true);
            }
        }

        // Home glyph and the actual two-tap function-key instruction.
        SDL_Texture* homeIcon = texCache.get(r, assetsRoot + "/icons/glyph_home.png");
        if (homeIcon) { SDL_Rect dst{300, 410, 40, 40}; SDL_RenderCopy(r, homeIcon, nullptr, &dst); }
        else drawText(r, fontLg, "⌂", 320, 430, th.textPrimary, true, true);
        drawText(r, fontSm, "pulsa FN dos veces", 320, 394, th.textPrimary, true, true);
        if (!nowPlaying.empty()) drawText(r, fontSm, "♫ " + nowPlaying, 42, 454, th.textMuted);
    }

    // 3DS/Switch-style prompt: "¿DESEAS SALIR DE [JUEGO]?" (Si con A, No con B)
    void renderSuspendPrompt(SDL_Renderer* r, TTF_Font* fontMd, TTF_Font* fontSm,
                             const ThemeColors& th, const std::string& activeTitle, int availableMemoryMb) {
        fillRoundedRect(r, 0, 0, 640, 480, 0, th.tintOverlay, 0.72f);
        UiSurface::drawPanel(r, 85, 130, 470, 220, 26, true, th);

        drawText(r, fontMd, "¿DESEAS SALIR DE " + activeTitle + "?", 320, 176, th.textPrimary, true, true);
        drawText(r, fontSm, "El juego está pausado y ocupa RAM.", 320, 212, th.textMuted, true, true);
        drawText(r, fontSm, availableMemoryMb >= 0 ? "RAM libre: " + std::to_string(availableMemoryMb) + " MB · cerrarlo libera memoria" : "Cerrarlo libera su memoria",
                 320, 234, th.textMuted, true, true);

        UiSurface::drawPanel(r, 130, 260, 175, 46, 23, suspendBtnIdx == 0, th);
        drawText(r, fontSm, "(A) Cerrar y abrir nuevo", 217, 283, th.textPrimary, true, true);

        UiSurface::drawPanel(r, 335, 260, 175, 46, 23, suspendBtnIdx == 1, th);
        drawText(r, fontSm, "(B) No", 422, 283, th.textPrimary, true, true);
    }
};

} // namespace madora
