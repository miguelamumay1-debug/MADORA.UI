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
    PopupTransition anim;
    int selectedProfile = 0;
    int suspendBtnIdx = 0; // 0 = Close & Launch, 1 = Cancel

    static void renderClockPill(SDL_Renderer* r, TTF_Font* fontSm, const ThemeColors& th,
                                const std::string& clockStr, float alpha = 1.0f) {
        GlassCache::drawGlass(r, 526, 12, 98, 34, 17, false, th, alpha);
        drawText(r, fontSm, clockStr, 575, 29, th.textPrimary, true, true, alpha);
    }

    // 13.png: First-time welcome
    void renderWelcome(SDL_Renderer* r, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm,
                       const ThemeColors& th, const std::string& clockStr) {
        GlassCache::drawBackdrop(r, th);
        renderClockPill(r, fontSm, th, clockStr);

        drawText(r, fontLg, "Bienvenido a R36s", 320, 124, th.textPrimary, true, true);
        drawText(r, fontSm, "Una nueva experiencia de uso para tu consola", 320, 162, th.textMuted, true, true);

        GlassCache::drawGlass(r, 200, 316, 240, 60, 30, true, th);
        drawText(r, fontMd, "empecemos", 320, 346, th.textPrimary, true, true);
    }

    // 14.png: Multi-user profile selector
    void renderProfiles(SDL_Renderer* r, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm,
                        const ThemeColors& th, const std::vector<std::string>& users,
                        const std::string& clockStr) {
        GlassCache::drawBackdrop(r, th);
        renderClockPill(r, fontSm, th, clockStr);

        drawText(r, fontLg, "Bienvenido de vuelta a R36s", 320, 108, th.textPrimary, true, true);

        int count = static_cast<int>(users.size()) + 1; // +1 for "+" button
        int circleSz = 116;
        int gap = 28;
        int totalW = count * circleSz + (count - 1) * gap;
        int startX = std::max(24, (640 - totalW) / 2);
        int cy = 190;

        for (int i = 0; i < count && i < 4; ++i) {
            int cx = startX + i * (circleSz + gap);
            bool sel = (i == selectedProfile);
            GlassCache::drawGlass(r, cx, cy, circleSz, circleSz, circleSz / 2, sel, th);
            if (i < (int)users.size()) {
                std::string initial = users[i].empty() ? "m" : users[i].substr(0, 1);
                drawText(r, fontLg, initial, cx + circleSz / 2, cy + circleSz / 2, th.textPrimary, true, true);
                drawText(r, fontSm, users[i], cx + circleSz / 2, cy + circleSz + 18,
                         sel ? th.textPrimary : th.textMuted, true, true);
            } else {
                drawText(r, fontLg, "+", cx + circleSz / 2, cy + circleSz / 2, th.textPrimary, true, true);
                drawText(r, fontSm, "New User", cx + circleSz / 2, cy + circleSz + 18,
                         sel ? th.textPrimary : th.textMuted, true, true);
            }
        }
    }

    // 11.png: Lockscreen with Continue sidebar + push "FN" to Home
    void renderLockscreen(SDL_Renderer* r, TextureCache& texCache, TTF_Font* fontLg, TTF_Font* fontMd, TTF_Font* fontSm,
                          const ThemeColors& th, const AppItem* continueItem, bool isSuspended,
                          const std::string& clockStr, const std::string& assetsRoot) {
        GlassCache::drawBackdrop(r, th);
        renderClockPill(r, fontSm, th, clockStr);

        // Left frosted glass sidebar (matching 11.png)
        GlassCache::drawGlass(r, 12, 12, 210, 456, 28, false, th);
        drawText(r, fontMd, isSuspended ? "Suspended" : "Continue", 117, 68, th.textPrimary, true, true);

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
            drawText(r, fontSm, isSuspended ? "(A) Resume Game" : "(A) Launch", 117, 316, th.focusBorder, true, true);
        } else {
            drawText(r, fontSm, "No active game", 117, 210, th.textMuted, true, true);
        }

        // Right unlock prompt: push "FN" to [Home circle]
        drawText(r, fontLg, "push \"FN\" to", 434, 174, th.textPrimary, true, true);
        GlassCache::drawGlass(r, 384, 214, 100, 100, 50, true, th);
        SDL_Texture* hTex = texCache.get(r, assetsRoot + "/icons/glyph_home.png");
        if (hTex) {
            SDL_Rect dst{406, 236, 56, 56};
            SDL_RenderCopy(r, hTex, nullptr, &dst);
        }
        drawText(r, fontSm, "or press B to unlock", 434, 344, th.textMuted, true, true);
    }

    // Switch-style prompt when a game is suspended and user launches another game
    void renderSuspendPrompt(SDL_Renderer* r, TTF_Font* fontMd, TTF_Font* fontSm,
                             const ThemeColors& th, const std::string& activeTitle, const std::string& nextTitle) {
        fillRoundedRect(r, 0, 0, 640, 480, 0, th.tintOverlay, 0.72f);
        GlassCache::drawGlass(r, 95, 130, 450, 220, 26, true, th);

        drawText(r, fontMd, "Suspend Software Active", 320, 168, th.textPrimary, true, true);
        drawText(r, fontSm, "Close '" + activeTitle + "' to open '" + nextTitle + "'?", 320, 206, th.textMuted, true, true);

        GlassCache::drawGlass(r, 135, 256, 170, 46, 23, suspendBtnIdx == 0, th);
        drawText(r, fontSm, "Close & Open", 220, 279, th.textPrimary, true, true);

        GlassCache::drawGlass(r, 335, 256, 170, 46, 23, suspendBtnIdx == 1, th);
        drawText(r, fontSm, "Cancel", 420, 279, th.textPrimary, true, true);
    }
};

} // namespace madora
