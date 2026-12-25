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
#include <ctime>

namespace madora {

class LockAndProfileView {
public:
    static constexpr int MAX_USERS = 9;
    PopupTransition anim;
    PopupTransition profileAnim;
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
    std::string pinInput;
    bool pinHelpVisible = false;
    int pinSelectedKey = 0;

    LockAndProfileView() {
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
    }

    static void renderClockPill(SDL_Renderer* r, TTF_Font* fontSm, const ThemeColors& th,
                                const std::string& clockStr, float alpha = 1.0f) {
        drawTextRight(r, fontSm, clockStr, 624, 9, th.textPrimary, alpha);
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
        fillRoundedRect(r, cx + cw - 172, cy + 266, 148, 32, 16, th.focusBorder, stepAlpha);
        const SDL_Color actionText = th.darkMode ? SDL_Color{11, 14, 23, 255} : SDL_Color{255, 255, 255, 255};
        drawText(r, fontSm, oobeStep == OOBE_STEPS - 1 ? "(A) Empezar" : "(A) Continuar", cx + cw - 98, cy + 282, actionText, true, true, stepAlpha);

        // Unified Stitch footer
        const int stepCount = std::max(0, std::min(OOBE_STEPS, oobeStep + 1));
        MadoraDesignEngine::drawPanel(r, 24, 434, 80, 26, 13, false, th);
        drawText(r, fontSm, "MADORA", 64, 447, th.textPrimary, true, true);
        drawText(r, fontSm, "Paso " + std::to_string(stepCount) + " de " + std::to_string(OOBE_STEPS), 116, 447, th.textMuted, false, true);
        drawTextRight(r, fontSm, "(B) Atrás   ·   (A) Confirmar", 616, 447, th.textPrimary);
    }

    // 14.png: Multi-user profile selector (up to 9 users + "+" button)
    void renderProfiles(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm, TTF_Font* iconFont,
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
        const int gapX = 16;
        const int gapY = 24;
        int rows = (total + cols - 1) / cols;
        int startY = (rows == 1) ? 168 : 136;

        for (int i = 0; i < total; ++i) {
            int row = i / cols;
            int col = i % cols;
            int rowCount = (row == rows - 1) ? (total - row * cols) : cols;
            int rowW = rowCount * circleSz + (rowCount - 1) * gapX;
            int startX = Grid640x480::snap((640 - rowW) / 2);
            int baseX = startX + col * (circleSz + gapX);
            int baseY = startY + row * (circleSz + gapY);
            const int drawSz = circleSz;
            const int cx = baseX;
            const int cy = baseY;

            bool sel = (i == selectedProfile);
            const bool isNewProfile = i >= static_cast<int>(users.size());
            MadoraDesignEngine::drawGridPanel(r, cx, cy, drawSz, drawSz, isNewProfile ? 24 : drawSz / 2, sel, th, intro);
            if (i < (int)users.size()) {
                SDL_Texture* avatar = nullptr;
                auto avatarIt = avatarPaths.find(users[i]);
                if (avatarIt != avatarPaths.end()) avatar = texCache.getRounded(r, avatarIt->second, 0.49f);
                if (avatar) {
                    SDL_SetTextureAlphaMod(avatar, static_cast<Uint8>(255 * intro));
                    int inset = 8;
                    SDL_Rect dst{cx + inset, cy + inset, drawSz - inset * 2, drawSz - inset * 2};
                    SDL_RenderCopy(r, avatar, nullptr, &dst);
                    SDL_SetTextureAlphaMod(avatar, 255);
                } else {
                    std::string initial = users[i].empty() ? "m" : users[i].substr(0, 1);
                    drawText(r, fontLg, initial, cx + drawSz / 2, cy + drawSz / 2, th.textPrimary, true, true, intro);
                }
                drawText(r, fontSm, users[i], cx + drawSz / 2, cy + drawSz + 16,
                         sel ? th.textPrimary : th.textMuted, true, true, intro);
            } else {
                drawMaterialIcon(r, iconFont, "sports_esports", cx + drawSz / 2, cy + drawSz / 2 - 8,
                                 sel ? th.focusBorder : th.textMuted, intro, 36);
                drawText(r, fontSm, "Nuevo usuario", cx + drawSz / 2, cy + drawSz + 16,
                         sel ? th.textPrimary : th.textMuted, true, true, intro);
            }
        }
    }

    // Stitch lock screen:
    // - When a game is suspended: clean paused backdrop + "Desbloquear consola con FN".
    // - When console is locked: exact 6-digit controller PIN keypad + profile card.
    void renderLockscreen(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm,
                          const ThemeColors& th, const std::vector<AppItem>& recommendations, bool isSuspended,
                          const std::string& activeUser, const std::string& avatarPath,
                          const std::string& clockStr, const std::string& assetsRoot,
                          const std::string& nowPlaying, int availableMemoryMb, SDL_Texture* wallpaperTex = nullptr,
                          SDL_Texture* pausedFrameTex = nullptr, const std::string& suspendedTitle = "",
                          float overlayAlpha = 1.0f, int distortionStyle = 0, int clockColor = 0,
                          int outlineStyle = 0, int continueScale = 100, bool hasPin = false,
                          const std::vector<std::string>& notifications = {}, float unlockProgress = 0.0f,
                          const MadoraConfig* config = nullptr) {
        (void)recommendations;
        (void)availableMemoryMb; (void)assetsRoot;
        const float alpha = std::max(0.0f, std::min(1.0f, overlayAlpha));
        if (pausedFrameTex) {
            SDL_SetTextureAlphaMod(pausedFrameTex, 255);
            SDL_Rect full{0, 0, 640, 480}; SDL_RenderCopy(r, pausedFrameTex, nullptr, &full);
            fillRoundedRect(r, 0, 0, 640, 480, 0, {12, 15, 22, 255}, 0.56f * alpha);
        } else {
            MadoraDesignEngine::drawBackground(r, th, wallpaperTex);
            if (!wallpaperTex && config) {
                const int style = config->lockBackgroundStyle;
                const SDL_Color tops[]={{29,38,68,255},{16,18,23,255},{57,32,57,255},{7,27,44,255},{16,18,23,255},{42,33,72,255}};
                fillRoundedRect(r,0,0,640,480,0,tops[std::clamp(style,0,5)]);
                if(style==4) {
                    for(int x=0;x<640;x+=28) fillRoundedRect(r,x,0,1,480,0,th.focusBorder,0.18f);
                    for(int y=0;y<480;y+=28) fillRoundedRect(r,0,y,640,1,0,th.focusBorder,0.18f);
                } else if(style!=1) {
                    // Cache-free bands keep the background inexpensive on the R36S.
                    for(int y=0;y<480;y+=8) {
                        float t=float(y)/480;
                        SDL_Color c=style==2?SDL_Color{105,55,86,255}:style==3?SDL_Color{16,73,101,255}:th.focusBorder;
                        fillRoundedRect(r,0,y,640,8,0,c,0.17f*t);
                    }
                }
            }
        }
        if (alpha <= 0.02f) return;
        const float intro = easeOutCubic(anim.progress);
        const int rise = static_cast<int>((1.0f - intro) * 10.0f);
        if (!pausedFrameTex && !wallpaperTex) {
            const float time = SDL_GetTicks() * 0.001f;
            const float phase = 0.5f + 0.5f*std::sin(time*0.78f);
            const SDL_Color glow = th.focusBorder;
            // Low-opacity drifting shapes, kept behind the clock and notices.
            const int xs[] = {54, 556, 520}, ys[] = {90, 70, 210}, sizes[] = {34,24,16};
            for (int i=0;i<3;++i) {
                int x=xs[i]+int(12*std::sin(time*0.55f+i*2.0f));
                int y=ys[i]+int(18*std::sin(time*0.9f+i*1.6f));
                fillRoundedRect(r,x,y,sizes[i],sizes[i],8,glow,alpha*(0.10f+phase*0.12f));
            }
        }

        const SDL_Color clockPalette[] = {
            th.textPrimary, {75, 151, 255, 255}, {174, 143, 255, 255},
            {91, 210, 166, 255}, {255, 255, 255, 255}
        };
        const SDL_Color clockTint = clockPalette[std::max(0, std::min(4, clockColor))];
        auto drawLockClock = [&](const std::string& text, int centerX, int centerY, float alphaMul, int distortion) {
            CachedTextTexture base = TextTextureCache::get(r, fontLg, text, clockTint);
            if (!base.texture) { drawText(r, fontLg, text, centerX, centerY, clockTint, true, true, alphaMul); return; }
            const int w = std::min(600, base.width);
            SDL_Rect dst{centerX - w / 2, centerY - base.height / 2, w, base.height};
            if (config) {
                const float scale = (config->lockClockSize == 0 ? 0.8f : config->lockClockSize == 2 ? 1.25f : 1.0f) * 2.5f;
                dst.w = int(dst.w*scale); dst.h = int(dst.h*scale);
                if (dst.w > 610) { dst.h = dst.h*610/dst.w; dst.w = 610; }
                dst.x = centerX-dst.w/2; dst.y = centerY-dst.h/2;
            }
            if (distortion == 1) {
                CachedTextTexture ghost = TextTextureCache::get(r, fontLg, text, {clockTint.r, clockTint.g, clockTint.b, 70});
                if (ghost.texture) { SDL_SetTextureAlphaMod(ghost.texture, 90); SDL_Rect g{dst.x + 2, dst.y + 2, dst.w, dst.h}; SDL_RenderCopy(r, ghost.texture, nullptr, &g); SDL_SetTextureAlphaMod(ghost.texture, 255); }
            } else if (distortion == 2) {
                dst.w = std::max(1, dst.w * 88 / 100);
                dst.x = centerX - dst.w / 2;
            } else if (distortion == 3) {
                CachedTextTexture cyan = TextTextureCache::get(r, fontLg, text, {87, 205, 255, 100});
                CachedTextTexture violet = TextTextureCache::get(r, fontLg, text, {199, 139, 255, 100});
                if (cyan.texture) { SDL_SetTextureAlphaMod(cyan.texture, 125); SDL_Rect g{dst.x - 2, dst.y, dst.w, dst.h}; SDL_RenderCopy(r, cyan.texture, nullptr, &g); SDL_SetTextureAlphaMod(cyan.texture, 255); }
                if (violet.texture) { SDL_SetTextureAlphaMod(violet.texture, 125); SDL_Rect g{dst.x + 2, dst.y, dst.w, dst.h}; SDL_RenderCopy(r, violet.texture, nullptr, &g); SDL_SetTextureAlphaMod(violet.texture, 255); }
            }
            SDL_SetTextureAlphaMod(base.texture, static_cast<Uint8>(255 * std::max(0.0f, std::min(1.0f, alphaMul))));
            SDL_RenderCopy(r, base.texture, nullptr, &dst);
            SDL_SetTextureAlphaMod(base.texture, 255);
        };
        auto drawLockContour = [&](int x, int y, int w, int h, int radius, float alphaMul) {
            if (outlineStyle > 0) {
                SDL_Color contour = outlineStyle == 2 ? th.focusBorder : th.cardBorder;
                MadoraDesignEngine::drawOutline(r, x, y, w, h, radius, contour,
                    alphaMul * (outlineStyle == 2 ? 0.92f : 0.68f));
            }
        };

        // The clean lock design keeps the large clock/date central. Suspended
        // games and PIN entry retain their compact status bar.
        if (isSuspended || hasPin) {
            MadoraDesignEngine::drawPanel(r, 18, 12 + rise, 98, 26, 13, false, th, alpha);
            drawText(r, fontSm, "Bloqueado", 67, 25 + rise, th.textPrimary, true, true, alpha);
            MadoraDesignEngine::drawPanel(r, 124, 12 + rise, 72, 26, 13, false, th, alpha);
            drawText(r, fontSm, "Madora", 160, 25 + rise, th.textMuted, true, true, alpha);
            drawLockClock(clockStr, 566, 25 + rise, alpha, distortionStyle);
        }

        if (isSuspended) {
            // Game suspended: simple, clean screen with "Desbloquear consola con FN"
            drawLockClock(clockStr, 320, 146 + rise, alpha * intro, distortionStyle);
            if (!suspendedTitle.empty()) {
                MadoraDesignEngine::drawPanel(r, 180, 184 + rise, 280, 32, 16, false, th, alpha * intro);
                std::string st = suspendedTitle.size() > 26 ? suspendedTitle.substr(0, 24) + "…" : suspendedTitle;
                drawText(r, fontSm, st + " · En pausa", 320, 200 + rise, th.textMuted, true, true, alpha * intro);
            }
            const int continueW = 340 * std::max(75, std::min(130, continueScale)) / 100;
            const int continueH = 48 * std::max(75, std::min(130, continueScale)) / 100;
            const int continueX = 320 - continueW / 2, continueY = 266 + rise - continueH / 2;
            fillRoundedRect(r, continueX, continueY, continueW, continueH, continueH / 2, {47, 111, 237, 255}, alpha * intro);
            drawLockContour(continueX, continueY, continueW, continueH, continueH / 2, alpha * intro);
            drawText(r, fontMd, "Desbloquear consola con FN", 320, 266 + rise, {255, 255, 255, 255}, true, true, alpha * intro);
            drawText(r, fontSm, "X · Cerrar juego     B · Ir a Inicio", 320, 310 + rise, th.textMuted, true, true, alpha * intro);
            if (!nowPlaying.empty()) drawText(r, fontSm, "♫ " + nowPlaying, 320, 446, th.textMuted, true, true, alpha);
            return;
        }

        if (!hasPin) {
            const int clockX = config ? 106 + config->lockClockX*214 : 320;
            const int clockY = config ? 76 + config->lockClockY*82 : 94;
            drawLockClock(clockStr, clockX, clockY + rise, alpha * intro, distortionStyle);
            std::time_t now = std::time(nullptr);
            std::tm local{};
#ifdef _WIN32
            localtime_s(&local, &now);
#else
            localtime_r(&now, &local);
#endif
            char dateText[64]{};
            std::strftime(dateText, sizeof(dateText), "%d/%m/%Y", &local);
            drawText(r, fontMd, dateText, config ? 106 + config->lockDateX*214 : 320,
                     (config ? 76 + config->lockDateY*82 : 142) + rise, th.textPrimary, true, true, alpha * intro);
            const int noticeX = config ? 106 + config->lockNoticesX*214 : 320;
            const int noticeY = config ? 76 + config->lockNoticesY*82 : 229;
            const int count = std::min(2, static_cast<int>(notifications.size()));
            if (count == 0) {
                MadoraDesignEngine::drawPanel(r, std::clamp(noticeX-100,8,432), noticeY-22 + rise, 200, 44, 20, false, th, alpha * intro);
                drawText(r, fontSm, "Todo al día", std::clamp(noticeX,108,532), noticeY + rise, th.textPrimary, true, true, alpha * intro);
            } else {
                for (int i = 0; i < count; ++i) {
                    const int y = std::clamp(noticeY - 20 + i*34, 30, 326) + rise;
                    const int x = std::clamp(noticeX-100,8,432);
                    MadoraDesignEngine::drawPanel(r, x, y, 200, 32, 16, false, th, alpha * intro);
                    drawTextWrapped(r, fontSm, notifications[i], x+12, y+7, 176, 1, th.textPrimary, alpha * intro);
                }
            }
            const float pulse = 0.5f + 0.5f * std::sin(static_cast<float>(now) * 2.6f);
            const int buttonY = 392 + rise;
            MadoraDesignEngine::drawPanel(r, 294, buttonY - 31, 52, 52, 26, true, th,
                                          alpha * intro, {th.focusBorder.r, th.focusBorder.g, th.focusBorder.b, 120});
            drawText(r, fontSm, "A", 320, buttonY - 5, th.textPrimary, true, true,
                     alpha * intro * (0.84f + 0.16f * pulse));
            fillRoundedRect(r, 296, buttonY + 26, static_cast<int>(48 * std::max(0.0f, std::min(1.0f, unlockProgress))), 3, 2, th.focusBorder, alpha * intro);
            drawText(r, fontSm, "Mantén A para desbloquear", 320, 432 + rise, th.textMuted, true, true, alpha * intro);
            return;
        }

        // Console suspended / locked: exact 6-digit controller PIN keypad matching reference
        const int cx = 24, cy = 96 + rise, cw = 592, ch = 282;
        MadoraDesignEngine::drawPanel(r, cx, cy, cw, ch, 24, false, th, alpha * intro);
        drawLockContour(cx, cy, cw, ch, 24, alpha * intro);

        // Left side: top status pill (clock + Madora), circular avatar, name + (X), PIN dots
        MadoraDesignEngine::drawPanel(r, cx + 60, cy + 16, 134, 26, 13, false, th, alpha * intro);
        drawText(r, fontSm, clockStr + " · Madora", cx + 122, cy + 29, th.textPrimary, true, true, alpha * intro);
        fillRoundedRect(r, cx + 174, cy + 23, 12, 12, 6, {22, 163, 74, 255}, alpha * intro);

        MadoraDesignEngine::drawPanel(r, cx + 82, cy + 52, 84, 84, 42, true, th, alpha * intro);
        SDL_Texture* avatar = avatarPath.empty() ? nullptr : texCache.getRounded(r, avatarPath, 0.49f);
        if (avatar) {
            SDL_Rect a{cx + 87, cy + 57, 74, 74};
            SDL_RenderCopy(r, avatar, nullptr, &a);
        } else {
            fillRoundedRect(r, cx + 87, cy + 57, 74, 74, 37, {47, 111, 237, 255}, alpha * intro);
            drawText(r, fontLg, activeUser.empty() ? "m" : activeUser.substr(0,1), cx + 124, cy + 94, {255,255,255,255}, true, true, alpha * intro);
        }

        std::string uname = activeUser.empty() ? "Jugador 1" : activeUser;
        if (uname.size() > 14) uname = uname.substr(0, 12) + "…";
        drawText(r, fontMd, uname, cx + 114, cy + 154, th.textPrimary, true, true, alpha * intro);
        MadoraDesignEngine::drawPanel(r, cx + 162, cy + 143, 22, 22, 11, false, th, alpha * intro);
        drawText(r, fontSm, "X", cx + 173, cy + 154, th.textPrimary, true, true, alpha * intro);

        drawText(r, fontSm, hasPin ? "Ingresa tu PIN" : "Sin PIN configurado", cx + 124, cy + 178, th.textPrimary, true, true, alpha * intro);
        drawText(r, fontSm, hasPin ? "Cruceta: elegir · A: confirmar" : "Pulsa (A) o (FN) para entrar", cx + 124, cy + 196, th.textMuted, true, true, alpha * intro);

        for (int d = 0; d < 6; ++d) {
            int dx = cx + 69 + d * 20;
            bool filled = d < static_cast<int>(pinInput.size());
            if (filled) fillRoundedRect(r, dx, cy + 216, 12, 12, 6, {47, 111, 237, 255}, alpha * intro);
            else MadoraDesignEngine::drawPanel(r, dx, cy + 216, 12, 12, 6, false, th, alpha * intro);
        }
        drawText(r, fontSm, hasPin ? "Cuenta local · PIN activo" : "Cuenta local · Sin PIN", cx + 124, cy + 248, th.textMuted, true, true, alpha * intro);

        // Right side: 3x4 controller PIN keypad
        static const char* numLabels[12] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "Borrar", "0", "Ayuda"};
        static const char* btnHints[12]  = {"↑", "←", "↓", "→", "L2", "R2", "L1", "R1", "Y", "⌫", "X", "?"};
        const int gx = cx + 236, gy = cy + 44, bw = 104, bh = 42, gapX = 10, gapY = 10;
        for (int k = 0; k < 12; ++k) {
            int col = k % 3, row = k / 3;
            int kx = gx + col * (bw + gapX), ky = gy + row * (bh + gapY);
            MadoraDesignEngine::drawPanel(r, kx, ky, bw, bh, 21, k == pinSelectedKey, th, alpha * intro, th.cardSurface);
            if (k == 9 || k == 11) {
                drawText(r, fontSm, std::string(btnHints[k]) + " " + numLabels[k], kx + bw / 2, ky + bh / 2, th.textPrimary, true, true, alpha * intro);
            } else {
                drawText(r, fontMd, numLabels[k], kx + 34, ky + bh / 2, th.textPrimary, true, true, alpha * intro);
                MadoraDesignEngine::drawPanel(r, kx + 54, ky + 10, 26, 22, 11, false, th, alpha * intro);
                drawText(r, fontSm, btnHints[k], kx + 67, ky + bh / 2, th.textMuted, true, true, alpha * intro);
            }
        }

        if (pinHelpVisible) {
            fillRoundedRect(r, cx + 236, cy + 226, 332, 34, 14, {47, 111, 237, 230}, alpha * intro);
            drawText(r, fontSm, "Pulsa los 6 botones del PIN en orden", cx + 402, cy + 243, {255,255,255,255}, true, true, alpha * intro);
        }

        // Unified footer
        MadoraDesignEngine::drawPanel(r, 18, 434, 80, 26, 13, false, th, alpha);
        drawText(r, fontSm, "MADORA", 58, 447, th.textPrimary, true, true, alpha);
        drawTextRight(r, fontSm, "(B) Borrar   ·   (X) Cambiar cuenta   ·   (SELECT) ¿Olvidaste tu PIN?", 622, 447, th.textMuted, alpha);
        if (!nowPlaying.empty()) drawText(r, fontSm, "♫ " + nowPlaying, 110, 447, th.textMuted, false, true, alpha);
    }

    // 3DS/Switch-style prompt: "¿DESEAS SALIR DE [JUEGO]?" (Si con A, No con B)
    void renderSuspendPrompt(SDL_Renderer* r, TTF_Font* fontMd, TTF_Font* fontSm,
                             const ThemeColors& th, const std::string& activeTitle, int availableMemoryMb,
                             bool openingAnother = true) {
        fillRoundedRect(r, 0, 0, 640, 480, 0, th.tintOverlay, 0.72f);
        MadoraDesignEngine::drawPanel(r, 85, 130, 470, 220, 26, true, th);

        drawText(r, fontMd, "¿DESEAS SALIR DE " + activeTitle + "?", 320, 176, th.textPrimary, true, true);
        drawText(r, fontSm, "El juego está pausado y ocupa RAM.", 320, 212, th.textMuted, true, true);
        drawText(r, fontSm, availableMemoryMb >= 0 ? "RAM libre: " + std::to_string(availableMemoryMb) + " MB · cerrarlo libera memoria" : "Cerrarlo libera su memoria",
                 320, 234, th.textMuted, true, true);

        MadoraDesignEngine::drawPanel(r, 130, 260, 175, 46, 23, suspendBtnIdx == 0, th);
        drawText(r, fontSm, openingAnother ? "(A) Cerrar y abrir nuevo" : "(A) Cerrar juego", 217, 283, th.textPrimary, true, true);

        MadoraDesignEngine::drawPanel(r, 335, 260, 175, 46, 23, suspendBtnIdx == 1, th);
        drawText(r, fontSm, "(B) No", 422, 283, th.textPrimary, true, true);
    }
};

} // namespace madora
