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

    static void renderClockPill(SDL_Renderer* r, TTF_Font* fontSm, const ThemeColors& th,
                                const std::string& clockStr, float alpha = 1.0f) {
        GlassCache::drawGlass(r, 526, 12, 98, 34, 17, false, th, alpha);
        drawText(r, fontSm, clockStr, 575, 29, th.textPrimary, true, true, alpha);
    }

    // Guided first-run setup with an illustration rail and controller hints.
    void renderOobe(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm,
                    const ThemeColors& th, const std::string& clockStr, const std::string& assetsRoot,
                    const std::string& userName, const std::string& profileAge, const std::string& favoriteTitle) {
        GlassCache::drawBackdrop(r, th);
        renderClockPill(r, fontSm, th, clockStr);
        static const char* titles[OOBE_STEPS] = {"Bienvenido a Madora", "Tu foto de perfil", "Tu nombre", "Sobre ti", "Juegos favoritos", "Pantalla de inicio", "Idioma", "Zona horaria", "Internet", "Paquetes y actualizaciones", "Términos de uso", "Uso de juegos y ports", "Todo listo"};
        static const char* details[OOBE_STEPS] = {"Vamos a preparar tu consola paso a paso.", "Elige una de las seis imágenes o carga una propia.", "Crea el nombre que aparecerá en tu perfil.", "Selecciona una edad aproximada; es opcional.", "Escoge un juego para guardarlo como favorito.", "Elige el aspecto de Madora.", "Selecciona el idioma de la interfaz.", "Elige tu zona horaria local.", "Configura la conexión Wi-Fi ahora o más tarde.", "Podrás instalar PortMaster y buscar actualizaciones desde Madora.", "Madora es una interfaz para tu consola. Úsala respetando las normas locales.", "Madora no incluye ROMs. Usa copias y archivos de juego que tengas derecho a utilizar.", "Que cada partida te regale un buen recuerdo. ¡Disfruta Madora!"};
        static const char* art[OOBE_STEPS] = {"glyph_home.png", "icon_profile.png", "icon_profile.png", "icon_profile.png", "icon_emulators.png", "icon_home.png", "glyph_settings.png", "glyph_settings.png", "glyph_wifi.png", "glyph_store.png", "glyph_settings.png", "icon_ports.png", "madora_wordmark.png"};
        static const char* avatars[6] = {"1F60A.png", "1F60E.png", "1F60D.png", "1F680.png", "1F3AE.png", "1F47E.png"};
        const int stepCount = std::max(0, std::min(OOBE_STEPS, oobeStep + 1));
        drawText(r, fontSm, std::to_string(stepCount) + " / " + std::to_string(OOBE_STEPS), 567, 54, th.textMuted, true, true);
        for (int s = 0; s < OOBE_STEPS; ++s) fillRoundedRect(r, 32 + s * 43, 28, 35, 4, 2, s == oobeStep ? th.focusBorder : th.cardBorder);
        GlassCache::drawGlass(r, 28, 76, 180, 326, 24, false, th);
        const std::string artPath = assetsRoot + "/icons/" + std::string(art[oobeStep]);
        SDL_Texture* illustration = texCache.getRounded(r, artPath, 0.18f);
        if (!illustration && oobeStep == 8) illustration = texCache.getRounded(r, assetsRoot + "/icons/icon_settings.png", 0.18f);
        if (illustration) { SDL_Rect dst{65, 151, 106, 106}; SDL_RenderCopy(r, illustration, nullptr, &dst); }
        drawText(r, fontSm, "CONFIGURACIÓN", 118, 112, th.textMuted, true, true);
        drawText(r, fontSm, "Paso " + std::to_string(stepCount), 118, 363, th.textMuted, true, true);
        GlassCache::drawGlass(r, 226, 76, 386, 326, 24, false, th);
        drawText(r, fontLg, titles[oobeStep], 248, 117, th.textPrimary, false, true);
        drawTextWrapped(r, fontSm, details[oobeStep], 248, 144, 334, 3, th.textMuted);
        if (oobeStep == 1) {
            for (int i = 0; i < 6; ++i) {
                int x = 257 + (i % 3) * 96, y = 205 + (i / 3) * 74;
                GlassCache::drawGlass(r, x, y, 72, 64, 18, i == oobeAvatarIndex, th);
                SDL_Texture* avatar = texCache.getRounded(r, assetsRoot + "/avatars/" + avatars[i], 0.49f);
                if (avatar) { SDL_Rect dst{x + 13, y + 5, 46, 46}; SDL_RenderCopy(r, avatar, nullptr, &dst); }
            }
            drawText(r, fontSm, "(Y) Subir foto  ·  (A) Elegir", 419, 370, th.textMuted, true, true);
        } else if (oobeStep == 2) drawText(r, fontMd, "Nombre: " + (userName.empty() ? "Sin elegir" : userName) + "   (A) Editar", 248, 236, th.textPrimary);
        else if (oobeStep == 3) drawText(r, fontMd, profileAge.empty() ? "Prefiero no indicarla" : profileAge, 248, 236, th.textPrimary);
        else if (oobeStep == 4) drawText(r, fontMd, favoriteTitle.empty() ? "Elige desde tu biblioteca (izquierda / derecha)" : "Favorito: " + favoriteTitle, 248, 236, th.textPrimary);
        else if (oobeStep == 5) drawText(r, fontMd, oobeChoice ? "Oscuro" : "Claro", 248, 236, th.textPrimary);
        else if (oobeStep == 6) drawText(r, fontMd, oobeChoice ? "English" : "Español", 248, 236, th.textPrimary);
        else if (oobeStep == 7) { static const char* zones[] = {"America/Bogota (UTC−5)", "America/Mexico_City", "America/Argentina/Buenos_Aires", "Europe/Madrid", "UTC"}; drawText(r, fontMd, zones[oobeTimezoneIndex % 5], 248, 236, th.textPrimary); }
        else if (oobeStep == 8) drawText(r, fontMd, "Pulsa A para abrir la herramienta Wi-Fi", 248, 236, th.textPrimary);
        else if (oobeStep == 9) drawText(r, fontMd, oobeChoice ? "Buscar actualización de Madora" : "Abrir PortMaster", 248, 236, th.textPrimary);
        else if (oobeStep == 10 || oobeStep == 11) drawText(r, fontSm, "A para confirmar y continuar · B para volver", 248, 250, th.textPrimary);
        else if (oobeStep == 12) drawText(r, fontMd, "¡Que lo disfrutes, " + (userName.empty() ? std::string("jugador") : userName) + "!", 248, 236, th.textPrimary);
        if (oobeStep == 3 || oobeStep == 5 || oobeStep == 6 || oobeStep == 7)
            drawText(r, fontSm, "← / → para cambiar · A continuar", 248, 300, th.textMuted);
        else if (oobeStep == 4) drawText(r, fontSm, "← / → elegir juego · Y marcar favorito · A continuar", 248, 300, th.textMuted);
        else if (oobeStep == 8) drawText(r, fontSm, "A abrir Wi-Fi · Y continuar sin conectar", 248, 300, th.textMuted);
        else if (oobeStep == 9) drawText(r, fontSm, "← / → elegir · A abrir · Y continuar", 248, 300, th.textMuted);
        drawText(r, fontSm, "B Atrás       A Continuar", 419, 383, th.textMuted, true, true);
        const float fade = 1.0f - easeOutCubic(oobeTransition.current);
        if (fade > 0.01f) fillRoundedRect(r, 0, 0, 640, 480, 0, th.tintOverlay, fade * 0.28f);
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
                if (avatarIt != avatarPaths.end()) avatar = texCache.getRounded(r, avatarIt->second, 0.49f);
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

    // Minimal lock screen inspired by the supplied graph-paper reference.
    void renderLockscreen(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm,
                          const ThemeColors& th, const std::vector<AppItem>& recommendations, bool isSuspended,
                          const std::string& activeUser, const std::string& avatarPath,
                          const std::string& clockStr, const std::string& assetsRoot,
                          const std::string& nowPlaying, int availableMemoryMb, SDL_Texture* wallpaperTex = nullptr,
                          SDL_Texture* pausedFrameTex = nullptr, const std::string& suspendedTitle = "",
                          float overlayAlpha = 1.0f) {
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
            GlassCache::drawBackdrop(r, th, art);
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
        SDL_SetRenderDrawColor(r, 30, 48, 65, 255);
        drawText(r, fontLg, clockStr, 42, 56, th.textPrimary, false, true);

        if (isSuspended) {
            const bool contSel = lockContinueSelected || recommendations.empty();
            GlassCache::drawGlass(r, 42, 164, 364, 90, 22, contSel, th);
            std::string title = suspendedTitle.empty() ? "Juego suspendido" : suspendedTitle;
            if (title.size() > 24) title = title.substr(0, 22) + "…";
            drawText(r, fontMd, "Continuar", 64, 184, th.textPrimary, false, true);
            drawText(r, fontSm, title, 64, 214, th.textMuted, false, true);
            drawText(r, fontSm, "(A) Reanudar", 342, 209, th.focusBorder, true, true);
        }

        // Recommendations stay in a vertical rail on the right.
        if (!recommendations.empty()) {
            drawText(r, fontSm, "JUEGOS", 518, 64, th.textMuted, true, true);
            for (int i = 0; i < static_cast<int>(recommendations.size()) && i < 4; ++i) {
                int y = 86 + i * 82;
                bool selected = (!isSuspended || !lockContinueSelected) && (i == lockRecommendationIdx);
                GlassCache::drawGlass(r, 452, y, 164, 70, 18, selected, th);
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
