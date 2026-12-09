#pragma once
#include <SDL2/SDL.h>
#include <algorithm>
#include <cmath>

namespace madora {

// Fast, restrained glass: draw rounded layers directly instead of baking
// full-size per-pixel textures for every card. This avoids first-open stutter
// and keeps the same light glass treatment on low-power RK3326 devices.
class SolidGlassEngine {
public:
    static void draw(SDL_Renderer* renderer, int x, int y, int w, int h, int radius,
                     bool focused, SDL_Color baseTint, SDL_Color borderTint,
                     int glassStrength, int glassRefraction, float alphaMul = 1.0f) {
        if (!renderer || w <= 2 || h <= 2 || alphaMul <= 0.01f) return;
        Uint8 oldR = 255, oldG = 255, oldB = 255, oldA = 255;
        SDL_BlendMode oldBlend = SDL_BLENDMODE_NONE;
        SDL_GetRenderDrawColor(renderer, &oldR, &oldG, &oldB, &oldA);
        SDL_GetRenderDrawBlendMode(renderer, &oldBlend);
        const int r = std::max(1, std::min(radius, std::min(w, h) / 2));
        const Uint8 strength = static_cast<Uint8>(std::max(0, std::min(100, glassStrength)));
        const Uint8 refraction = static_cast<Uint8>(std::max(0, std::min(100, glassRefraction)));
        const Uint8 alpha = static_cast<Uint8>(255.0f * std::max(0.0f, std::min(1.0f, alphaMul)));

        // Short offset shadow and a soft outer edge create depth without a neon halo.
        rounded(renderer, x, y + 2, w, h, r, {20, 30, 48, static_cast<Uint8>((focused ? 22 : 15) * alpha / 255)});
        SDL_Color body = baseTint;
        body.a = static_cast<Uint8>(std::min(190, (48 + strength * 3 / 5) * alpha / 255));
        rounded(renderer, x, y, w, h, r, body);

        SDL_Color edge = focused ? borderTint : SDL_Color{255, 255, 255, 82};
        edge.a = static_cast<Uint8>((focused ? 145 : 76) * alpha / 255);
        outline(renderer, x, y, w, h, r, edge);

        // Quiet top reflection; intensity follows the existing glass control.
        SDL_Color sheen{255, 255, 255, static_cast<Uint8>((10 + refraction * 2 / 5) * alpha / 255)};
        horizontalRoundBand(renderer, x + 2, y + 1, w - 4, std::max(1, std::min(3, h / 12)), r, sheen);
        SDL_SetRenderDrawColor(renderer, oldR, oldG, oldB, oldA);
        SDL_SetRenderDrawBlendMode(renderer, oldBlend);
    }

    static void clear() {}

private:
    static void rounded(SDL_Renderer* r, int x, int y, int w, int h, int rad, SDL_Color c) {
        if (w <= 0 || h <= 0 || c.a == 0) return;
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
        SDL_Rect middle{x + rad, y, w - 2 * rad, h};
        SDL_Rect sides{x, y + rad, w, h - 2 * rad};
        if (middle.w > 0) SDL_RenderFillRect(r, &middle);
        if (sides.h > 0) SDL_RenderFillRect(r, &sides);
        for (int dy = 0; dy < rad; ++dy) {
            const int dx = static_cast<int>(std::sqrt(static_cast<double>(rad * rad - (rad - dy) * (rad - dy))));
            SDL_RenderDrawLine(r, x + rad - dx, y + dy, x + w - rad + dx - 1, y + dy);
            SDL_RenderDrawLine(r, x + rad - dx, y + h - 1 - dy, x + w - rad + dx - 1, y + h - 1 - dy);
        }
    }

    static void outline(SDL_Renderer* r, int x, int y, int w, int h, int rad, SDL_Color c) {
        // 1 px rounded outline, rendered as sparse corner arcs plus straight edges.
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
        SDL_RenderDrawLine(r, x + rad, y, x + w - rad - 1, y);
        SDL_RenderDrawLine(r, x + rad, y + h - 1, x + w - rad - 1, y + h - 1);
        SDL_RenderDrawLine(r, x, y + rad, x, y + h - rad - 1);
        SDL_RenderDrawLine(r, x + w - 1, y + rad, x + w - 1, y + h - rad - 1);
        for (int i = 0; i <= rad; ++i) {
            const int d = rad - static_cast<int>(std::sqrt(static_cast<double>(rad * rad - i * i)));
            SDL_RenderDrawPoint(r, x + rad - i, y + d);
            SDL_RenderDrawPoint(r, x + w - rad - 1 + i, y + d);
            SDL_RenderDrawPoint(r, x + rad - i, y + h - 1 - d);
            SDL_RenderDrawPoint(r, x + w - rad - 1 + i, y + h - 1 - d);
        }
    }

    static void horizontalRoundBand(SDL_Renderer* r, int x, int y, int w, int h, int rad, SDL_Color c) {
        if (w <= 0 || h <= 0) return;
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
        SDL_Rect band{x + std::min(rad, w / 2), y, std::max(0, w - 2 * rad), h};
        if (band.w) SDL_RenderFillRect(r, &band);
        const int cap = std::min(rad, w / 2);
        for (int i = 0; i < cap; ++i) {
            const int dx = cap - static_cast<int>(std::sqrt(static_cast<double>(cap * cap - i * i)));
            SDL_RenderDrawLine(r, x + i, y + dx, x + i, y + h - 1);
            SDL_RenderDrawLine(r, x + w - 1 - i, y + dx, x + w - 1 - i, y + h - 1);
        }
    }
};

} // namespace madora
