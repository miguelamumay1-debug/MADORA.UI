#pragma once
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <algorithm>
#include <cmath>
#include <string>

namespace madora {

struct ThemeColors {
    SDL_Color bgTop       {250, 252, 255, 255};
    SDL_Color bgBottom    {242, 247, 253, 255};
    SDL_Color cardBg      {255, 255, 255, 242};
    SDL_Color cardBorder  {202, 226, 247, 255};
    SDL_Color focusBorder {110, 185, 248, 255};
    SDL_Color focusGlow   {160, 215, 255, 90};
    SDL_Color shadow      {130, 165, 205, 32};
    SDL_Color textPrimary {24, 30, 38, 255};
    SDL_Color textMuted   {105, 118, 134, 255};
    SDL_Color tintOverlay {225, 240, 255, 255};
};

inline void setColor(SDL_Renderer* r, SDL_Color c, float alphaMul = 1.0f) {
    Uint8 a = static_cast<Uint8>(std::max(0.0f, std::min(255.0f, c.a * alphaMul)));
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, a);
}

inline void fillRoundedRect(SDL_Renderer* r, int x, int y, int w, int h, int rad, SDL_Color c, float alphaMul = 1.0f) {
    if (w <= 0 || h <= 0) return;
    rad = std::min(rad, std::min(w, h) / 2);
    setColor(r, c, alphaMul);

    SDL_Rect mid{x + rad, y, w - 2 * rad, h};
    SDL_RenderFillRect(r, &mid);
    SDL_Rect left{x, y + rad, rad, h - 2 * rad};
    SDL_RenderFillRect(r, &left);
    SDL_Rect right{x + w - rad, y + rad, rad, h - 2 * rad};
    SDL_RenderFillRect(r, &right);

    // Rounded corners via scanlines
    for (int dy = 0; dy < rad; ++dy) {
        int dx = static_cast<int>(std::floor(std::sqrt(static_cast<double>(rad * rad - (rad - dy) * (rad - dy)))));
        int lx = x + rad - dx;
        int rx = x + w - rad + dx - 1;
        SDL_RenderDrawLine(r, lx, y + dy, rx, y + dy);
        SDL_RenderDrawLine(r, lx, y + h - 1 - dy, rx, y + h - 1 - dy);
    }
}

inline void drawRoundedRectBorder(SDL_Renderer* r, int x, int y, int w, int h, int rad, int thickness, SDL_Color c, float alphaMul = 1.0f) {
    for (int t = 0; t < thickness; ++t) {
        int tx = x + t, ty = y + t, tw = w - 2 * t, th = h - 2 * t;
        int trad = std::max(1, rad - t);
        if (tw <= 0 || th <= 0) break;
        setColor(r, c, alphaMul);
        SDL_RenderDrawLine(r, tx + trad, ty, tx + tw - trad, ty);
        SDL_RenderDrawLine(r, tx + trad, ty + th - 1, tx + tw - trad, ty + th - 1);
        SDL_RenderDrawLine(r, tx, ty + trad, tx, ty + th - trad);
        SDL_RenderDrawLine(r, tx + tw - 1, ty + trad, tx + tw - 1, ty + th - trad);

        for (int dy = 0; dy <= trad; ++dy) {
            int dx = static_cast<int>(std::round(std::sqrt(static_cast<double>(trad * trad - (trad - dy) * (trad - dy)))));
            SDL_RenderDrawPoint(r, tx + trad - dx, ty + dy);
            SDL_RenderDrawPoint(r, tx + tw - 1 - trad + dx, ty + dy);
            SDL_RenderDrawPoint(r, tx + trad - dx, ty + th - 1 - dy);
            SDL_RenderDrawPoint(r, tx + tw - 1 - trad + dx, ty + th - 1 - dy);
        }
    }
}

inline void drawSoftShadow(SDL_Renderer* r, int x, int y, int w, int h, int rad, SDL_Color shadowCol, float alphaMul = 1.0f) {
    for (int i = 3; i >= 1; --i) {
        SDL_Color c = shadowCol;
        c.a = static_cast<Uint8>(shadowCol.a / (i + 1));
        fillRoundedRect(r, x - i, y + i * 2, w + i * 2, h + i * 2, rad + i, c, alphaMul);
    }
}

inline void drawText(SDL_Renderer* r, TTF_Font* font, const std::string& text, int x, int y, SDL_Color col, bool centerX = false, bool centerY = false) {
    if (!font || text.empty()) return;
    SDL_Surface* surf = TTF_RenderUTF8_Blended(font, text.c_str(), col);
    if (!surf) return;
    SDL_Texture* tex = SDL_CreateTextureFromSurface(r, surf);
    if (tex) {
        SDL_Rect dst{
            centerX ? x - surf->w / 2 : x,
            centerY ? y - surf->h / 2 : y,
            surf->w,
            surf->h
        };
        SDL_RenderCopy(r, tex, nullptr, &dst);
        SDL_DestroyTexture(tex);
    }
    SDL_FreeSurface(surf);
}

} // namespace madora
