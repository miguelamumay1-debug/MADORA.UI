#pragma once
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <sstream>
#include <cstdint>
#include <vector>
#include <unordered_map>
#include "GridLayout.hpp"

namespace madora {

inline std::string materialSymbolUtf8(const std::string& name) {
    static const std::unordered_map<std::string, uint32_t> glyphs = {
        {"account_circle", 0xe853}, {"apps", 0xe5c3}, {"arrow_back", 0xe5c4},
        {"battery_full", 0xe1a4}, {"check", 0xe5ca}, {"close", 0xe5cd},
        {"brightness_6", 0xe3ab}, {"celebration", 0xea65},
        {"edit", 0xe3c9}, {"expand_more", 0xe5cf}, {"folder", 0xe2c7},
        {"home", 0xe88a}, {"image", 0xe3f4}, {"install_desktop", 0xeb71}, {"language", 0xe894}, {"library_books", 0xe02f}, {"lock", 0xe897},
        {"menu", 0xe5d2}, {"notifications", 0xe7f4}, {"perm_media", 0xe8a7},
        {"music_note", 0xe405}, {"palette", 0xe40a}, {"person", 0xe7fd}, {"photo_library", 0xe413}, {"play_arrow", 0xe037}, {"power_settings_new", 0xe8ac},
        {"policy", 0xea17}, {"router", 0xe328}, {"schedule", 0xe8b5}, {"search", 0xe8b6}, {"settings", 0xe8b8},
        {"sports_esports", 0xea28}, {"tune", 0xe429},
        {"system_update", 0xe62a}, {"translate", 0xe8e2}, {"update", 0xe923},
        {"videogame_asset", 0xe338}, {"wifi", 0xe63e}
    };
    auto it = glyphs.find(name);
    if (it == glyphs.end()) return {};
    const uint32_t cp = it->second;
    std::string out;
    out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
    out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
    out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    return out;
}

struct ThemeColors {
    bool darkMode = false;
    int glassTransparency = 54;
    SDL_Color bgTop           {250, 248, 255, 255}; // #FAF8FF
    SDL_Color bgBottom        {242, 243, 254, 255}; // #F2F3FE
    SDL_Color gridLine        {223, 226, 243, 255}; // #DFE2F3
    SDL_Color cardBg          {255, 255, 255, 236}; // #FFFFFF
    SDL_Color cardSurface     {237, 237, 248, 235}; // #EDEDF8
    SDL_Color cardBorder      {194, 198, 215, 230}; // #C2C6D7
    SDL_Color focusBorder     {47, 111, 237, 255};  // #2F6FED
    SDL_Color success         {22, 163, 74, 255};   // #16A34A
    SDL_Color warning         {217, 119, 6, 255};   // #D97706
    SDL_Color textPrimary     {25, 27, 35, 255};    // #191B23
    SDL_Color textMuted       {66, 70, 84, 255};    // #424654
    SDL_Color tintOverlay     {250, 248, 255, 255}; // #FAF8FF

    static ThemeColors light() { return ThemeColors{}; }

    static ThemeColors dark() {
        ThemeColors d;
        d.darkMode        = true;
        d.bgTop           = {19, 24, 37, 255};      // #131825 · Doggy canvas
        d.bgBottom        = {11, 14, 23, 255};      // #0B0E17
        d.gridLine        = {37, 44, 61, 255};      // quiet divider tone
        d.cardBg          = {27, 33, 48, 255};      // flat dark surface
        d.cardSurface     = {36, 45, 65, 255};      // focused surface
        d.cardBorder      = {55, 64, 84, 255};      // understated outline
        d.focusBorder     = {143, 168, 255, 255};   // #8FA8FF · Doggy blue
        d.textPrimary     = {238, 241, 251, 255};   // #EEF1FB
        d.textMuted       = {153, 163, 189, 255};   // #99A3BD
        d.tintOverlay     = {11, 14, 23, 255};      // #0B0E17
        return d;
    }

    static ThemeColors fromConfig(bool darkMode, int accentIdx, int bgStyleIdx, int glassTransparency = 54) {
        ThemeColors t = darkMode ? dark() : light();
        t.glassTransparency = std::clamp(glassTransparency, 20, 80);

        if (!darkMode) {
            if (bgStyleIdx == 1) { t.bgTop = {253, 254, 255, 255}; t.bgBottom = {246, 248, 254, 255}; }
            else if (bgStyleIdx == 2) { t.bgTop = {240, 252, 246, 255}; t.bgBottom = {226, 245, 237, 255}; }
            else if (bgStyleIdx == 3) { t.bgTop = {254, 244, 248, 255}; t.bgBottom = {248, 232, 242, 255}; }
        } else {
            if (bgStyleIdx == 1) { t.bgTop = {12, 14, 21, 255}; t.bgBottom = {8, 10, 16, 255}; }
            else if (bgStyleIdx == 2) { t.bgTop = {14, 26, 24, 255}; t.bgBottom = {10, 18, 18, 255}; }
            else if (bgStyleIdx == 3) { t.bgTop = {26, 18, 28, 255}; t.bgBottom = {16, 12, 20, 255}; }
        }

        const SDL_Color accents[] = {
            darkMode ? SDL_Color{143, 168, 255, 255} : SDL_Color{47, 111, 237, 255}, // Doggy blue
            {111, 217, 208, 255}, // Mint
            {255, 159, 196, 255}, // Soft coral
            {185, 155, 255, 255}, // Lavender
            {255, 176, 0, 255},   // Warm amber
            darkMode ? SDL_Color{137, 222, 255, 255} : SDL_Color{0, 105, 155, 255},
            darkMode ? SDL_Color{255, 181, 132, 255} : SDL_Color{161, 74, 20, 255},
            darkMode ? SDL_Color{191, 225, 132, 255} : SDL_Color{76, 112, 19, 255}
        };
        if (accentIdx < 8) t.focusBorder = accents[std::max(0, accentIdx)];
        else {
            const SDL_Color hues[] = {{240,70,80,255},{245,135,50,255},{235,195,45,255},
                {95,185,85,255},{45,185,175,255},{65,135,240,255},{145,95,225,255},{225,80,155,255}};
            const int n = std::clamp(accentIdx - 8, 0, 71);
            const auto h = hues[n / 9];
            const float v = (n % 9 - 4) / 5.0f;
            auto shade = [v](int c) { return Uint8(std::clamp(v >= 0 ? c*(1-v) : c+(255-c)*(-v),0.0f,255.0f)); };
            t.focusBorder = {shade(h.r), shade(h.g), shade(h.b), 255};
        }
        return t;
    }
};

inline void setColor(SDL_Renderer* r, SDL_Color c, float alphaMul = 1.0f) {
    Uint8 a = static_cast<Uint8>(std::max(0.0f, std::min(255.0f, c.a * alphaMul)));
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, a);
}

inline int consistentCornerRadius(int w, int h, int requested) {
    if (w <= 0 || h <= 0 || requested <= 0) return 0;
    const int limit = std::min(w, h) / 2;
    if (requested >= limit) return limit;
    const int snapped = ((requested + Grid640x480::Unit / 2) / Grid640x480::Unit) * Grid640x480::Unit;
    return std::min(limit, snapped);
}

inline void fillRoundedRect(SDL_Renderer* r, int x, int y, int w, int h, int rad, SDL_Color c, float alphaMul = 1.0f) {
    if (!r || w <= 0 || h <= 0) return;
    if (rad <= 0) {
        SDL_BlendMode previous = SDL_BLENDMODE_NONE;
        SDL_GetRenderDrawBlendMode(r, &previous);
        const bool needsBlend = alphaMul < 0.999f || c.a < 255;
        if (needsBlend) SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        setColor(r, c, alphaMul);
        SDL_Rect rect{x, y, w, h};
        SDL_RenderFillRect(r, &rect);
        if (needsBlend) SDL_SetRenderDrawBlendMode(r, previous);
        return;
    }
    rad = consistentCornerRadius(w, h, rad);
    if (rad == 0) { setColor(r, c, alphaMul); SDL_Rect rect{x, y, w, h}; SDL_RenderFillRect(r, &rect); return; }
    SDL_BlendMode previous = SDL_BLENDMODE_NONE;
    SDL_GetRenderDrawBlendMode(r, &previous);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    setColor(r, c, alphaMul);
    auto drawAAEdge = [&](int px, int py, float coverage) {
        coverage = std::max(0.0f, std::min(1.0f, coverage));
        if (coverage <= 0.0f || px < x || px >= x + w || py < y || py >= y + h) return;
        SDL_SetRenderDrawColor(r, c.r, c.g, c.b,
            static_cast<Uint8>(std::max(0.0f, std::min(255.0f, c.a * alphaMul * coverage))));
        SDL_RenderDrawPoint(r, px, py);
    };
    auto drawRoundedRow = [&](int py, float leftEdge, float rightEdge) {
        const int leftPixel = static_cast<int>(std::floor(leftEdge));
        const int rightPixel = static_cast<int>(std::floor(rightEdge));
        const int fullStart = static_cast<int>(std::ceil(leftEdge));
        const int fullEnd = rightPixel - 1;
        if (fullEnd >= fullStart) {
            setColor(r, c, alphaMul);
            SDL_RenderDrawLine(r, fullStart, py, fullEnd, py);
        }
        drawAAEdge(leftPixel, py, static_cast<float>(fullStart) - leftEdge);
        drawAAEdge(rightPixel, py, rightEdge - rightPixel);
    };
    // Fill the rectangular middle in one operation. The previous version sent
    // one SDL draw call for every row of every card, which is costly on the
    // software renderer used by some handheld builds.
    if (h > 2 * rad) {
        setColor(r, c, alphaMul);
        SDL_Rect middle{x, y + rad, w, h - 2 * rad};
        SDL_RenderFillRect(r, &middle);
    }
    for (int row = 0; row < rad; ++row) {
        const float dy = static_cast<float>(rad) - (static_cast<float>(row) + 0.5f);
        const float dx = std::sqrt(std::max(0.0f, static_cast<float>(rad * rad) - dy * dy));
        drawRoundedRow(y + row, static_cast<float>(x + rad) - dx,
                       static_cast<float>(x + w - rad) + dx);
        drawRoundedRow(y + h - 1 - row, static_cast<float>(x + rad) - dx,
                       static_cast<float>(x + w - rad) + dx);
    }
    SDL_SetRenderDrawBlendMode(r, previous);
}

// Madora's SDL visual system keeps large surfaces solid and reserves its
// frosted material for compact icon plates.
class MadoraDesignEngine {
public:
#if SDL_VERSION_ATLEAST(2, 0, 18)
    // Batch the rounded silhouette and its outline instead of issuing a draw
    // call for every corner scanline on each animation frame.
    static bool drawBatchedPanel(SDL_Renderer* r, int x, int y, int w, int h, int radius,
                                 SDL_Color body, SDL_Color border, float alpha, float borderAlpha,
                                 bool glassMaterial = true) {
        constexpr int segments = 8;
        constexpr int count = 4 * (segments + 1);
        struct Unit { float x, y; };
        static const auto arc = [] {
            std::array<Unit, segments + 1> a{};
            for (int i = 0; i <= segments; ++i) {
                const float t = 1.57079632679f * i / segments;
                a[i] = {std::cos(t), std::sin(t)};
            }
            return a;
        }();
        auto color = [](SDL_Color c, float a) {
            c.a = static_cast<Uint8>(std::max(0.0f, std::min(255.0f, c.a * a)));
            return c;
        };
        auto mix = [](SDL_Color a, SDL_Color b, float amount) {
            amount = std::clamp(amount, 0.0f, 1.0f);
            auto channel = [amount](Uint8 x, Uint8 y) {
                return static_cast<Uint8>(std::lround(x + (y - x) * amount));
            };
            return SDL_Color{channel(a.r,b.r), channel(a.g,b.g), channel(a.b,b.b), channel(a.a,b.a)};
        };
        SDL_Vertex fill[count + 1]{}, ring[count * 2]{};
        SDL_Vertex glassEdge[count * 4]{};
        int fillIndices[count * 3]{}, ringIndices[count * 12]{};
        const SDL_Color topBody = glassMaterial ? mix(body, {255,255,255,body.a}, body.a < 240 ? 0.23f : 0.08f) : body;
        const SDL_Color bottomBody = glassMaterial ? mix(body, {0,0,0,body.a}, 0.10f) : body;
        auto surfaceAt = [&](float py) {
            const float vertical = std::clamp((py - y) / std::max(1.0f, static_cast<float>(h)), 0.0f, 1.0f);
            SDL_Color c = mix(topBody, bottomBody, vertical);
            c.a = body.a;
            return color(c, alpha);
        };
        fill[0].position = {x + w / 2.0f, y + h / 2.0f};
        fill[0].color = surfaceAt(y + h / 2.0f);
        const float shadowAlpha = glassMaterial ? alpha * 0.12f : 0.0f;
        int n = 0;
        for (int corner = 0; corner < 4; ++corner) {
            const float cx = (corner == 0 || corner == 3) ? x + radius : x + w - radius;
            const float cy = corner < 2 ? y + radius : y + h - radius;
            for (int i = 0; i <= segments; ++i) {
                // Walk clockwise from the top edge.
                const Unit u = arc[i];
                const float dx = corner == 0 ? -u.x : corner == 1 ? u.y : corner == 2 ? u.x : -u.y;
                const float dy = corner == 0 ? -u.y : corner == 1 ? -u.x : corner == 2 ? u.y : u.x;
                const float px = cx + radius * dx, py = cy + radius * dy;
                fill[n + 1].position = {px, py};
                fill[n + 1].color = surfaceAt(py);
                const float topReflection = glassMaterial
                    ? 1.0f - std::clamp((py - y) / std::max(1.0f, h * 0.78f), 0.0f, 1.0f) : 0.0f;
                const SDL_Color rim = glassMaterial
                    ? mix(border, {255,255,255,255}, 0.12f + topReflection * 0.48f) : border;
                ring[2*n].position = {px, py};
                ring[2*n+1].position = {cx + std::max(0.0f, radius - 2.0f) * dx,
                                       cy + std::max(0.0f, radius - 2.0f) * dy};
                ring[2*n].color = color(rim, borderAlpha * (glassMaterial ? (0.55f + topReflection * 0.38f) : 1.0f));
                ring[2*n+1].color = glassMaterial
                    ? color({255,255,255,255}, alpha * (0.10f + topReflection * 0.11f))
                    : color(border, borderAlpha);
                // A short, low-opacity shadow fades away below the panel.
                glassEdge[4*n].position = {px, py + 5.0f};
                glassEdge[4*n].color = {0,0,0,0};
                glassEdge[4*n+1].position = {px, py + 1.5f};
                glassEdge[4*n+1].color = color({0,0,0,255}, shadowAlpha);
                glassEdge[4*n+2] = ring[2*n];
                glassEdge[4*n+3] = ring[2*n+1];
                ++n;
            }
        }
        for (int i = 0; i < count; ++i) {
            const int next = (i + 1) % count;
            fillIndices[3*i] = 0; fillIndices[3*i+1] = i+1; fillIndices[3*i+2] = next+1;
            const int a = i * 4, b = next * 4;
            if (glassMaterial) {
                const int edge = i * 12;
                ringIndices[edge] = a; ringIndices[edge+1] = b; ringIndices[edge+2] = a+1;
                ringIndices[edge+3] = a+1; ringIndices[edge+4] = b; ringIndices[edge+5] = b+1;
                ringIndices[edge+6] = a+2; ringIndices[edge+7] = b+2; ringIndices[edge+8] = a+3;
                ringIndices[edge+9] = a+3; ringIndices[edge+10] = b+2; ringIndices[edge+11] = b+3;
            } else {
                const int edge = i * 6;
                ringIndices[edge] = 2*i; ringIndices[edge+1] = 2*next; ringIndices[edge+2] = 2*i+1;
                ringIndices[edge+3] = 2*i+1; ringIndices[edge+4] = 2*next; ringIndices[edge+5] = 2*next+1;
            }
        }
        if (SDL_RenderGeometry(r, nullptr, fill, count + 1, fillIndices, count * 3) != 0) return false;
        if (glassMaterial) SDL_RenderGeometry(r, nullptr, glassEdge, count * 4, ringIndices, count * 12);
        else SDL_RenderGeometry(r, nullptr, ring, count * 2, ringIndices, count * 6);
        return true;
    }
#endif
    static float glassOpacity(const ThemeColors& th, bool focused = false) {
        const float level = (std::clamp(th.glassTransparency, 20, 80) - 20) / 60.0f;
        // Higher setting values make icon plates milkier and less transparent.
        return std::clamp(0.90f + level * 0.08f + (focused ? 0.01f : 0.0f), 0.88f, 0.99f);
    }

    static void drawGlassIcon(SDL_Renderer* r, int x, int y, int w, int h, int rad,
                              bool focused, const ThemeColors& th, float alphaMul = 1.0f,
                              SDL_Color tintFill = {0, 0, 0, 0}) {
        if (!r || w <= 0 || h <= 0) return;
        SDL_Color body = tintFill.a ? tintFill :
            (th.darkMode ? SDL_Color{56, 68, 91, 255} : SDL_Color{248, 250, 255, 255});
        body.a = static_cast<Uint8>(std::lround(255.0f * glassOpacity(th, focused)));
        const int radius = consistentCornerRadius(w, h, rad);
        const SDL_Color border = focused ? th.focusBorder : th.cardBorder;
#if SDL_VERSION_ATLEAST(2, 0, 18)
        if (radius > 0 && drawBatchedPanel(r, x, y, w, h, radius, body, border,
                                           alphaMul, alphaMul * (focused ? 0.94f : 0.62f), true)) return;
#endif
        fillRoundedRect(r, x, y + 2, w, h, radius, {0,0,0,255}, alphaMul * 0.10f);
        fillRoundedRect(r, x, y, w, h, radius, body, alphaMul);
        drawRoundedOutline(r, x, y, w, h, radius, border, alphaMul * (focused ? 0.94f : 0.62f));
        fillRoundedRect(r, x + 4, y + 2, std::max(1, w - 8), 2, 1,
                        {255,255,255,255}, alphaMul * 0.18f);
    }

    static void drawPanel(SDL_Renderer* r, int x, int y, int w, int h, int rad, bool focused,
                          const ThemeColors& th, float alphaMul = 1.0f, SDL_Color tintFill = {0, 0, 0, 0}) {
        if (w <= 0 || h <= 0) return;
        const bool customFill = tintFill.a != 0;
        SDL_Color body = customFill ? tintFill : (focused ? th.cardSurface : th.cardBg);
        if (!customFill) body.a = 255;
        const int radius = consistentCornerRadius(w, h, rad);
        SDL_Color border = focused ? th.focusBorder : th.cardBorder;
#if SDL_VERSION_ATLEAST(2, 0, 18)
        if (radius > 0 && drawBatchedPanel(r, x, y, w, h, radius, body, border,
                                          alphaMul, alphaMul * (focused ? 0.90f : 0.52f), false)) return;
#endif
        fillRoundedRect(r, x, y, w, h, radius, body, alphaMul);
        drawRoundedOutline(r, x, y, w, h, radius, border, alphaMul * (focused ? 1.0f : 0.44f));
    }

    static void drawGridPanel(SDL_Renderer* r, int x, int y, int w, int h, int rad, bool focused,
                              const ThemeColors& th, float alphaMul = 1.0f,
                              SDL_Color tintFill = {0, 0, 0, 0}) {
        const SDL_Rect box = Grid640x480::rect(x, y, w, h);
        drawPanel(r, box.x, box.y, box.w, box.h, rad, focused, th, alphaMul, tintFill);
    }

    static void drawBackground(SDL_Renderer* r, const ThemeColors& th, SDL_Texture* wallpaperTex = nullptr) {
        if (!r) return;
        if (wallpaperTex) {
            SDL_RenderCopy(r, wallpaperTex, nullptr, nullptr);
            // A single matte veil keeps wallpaper visible and text readable.
            fillRoundedRect(r, 0, 0, 640, 480, 0, th.bgTop, 0.48f);
            return;
        }
        setColor(r, th.bgTop);
        SDL_RenderClear(r);
    }

    static void drawButton(SDL_Renderer* r, int x, int y, int w, int h, bool active,
                           const ThemeColors& th, float alpha = 1.0f) {
        drawPanel(r, x, y, w, h, std::min(12, h / 2), active, th, alpha,
                  active ? th.cardSurface : th.cardBg);
    }

    static void drawOutline(SDL_Renderer* r, int x, int y, int w, int h, int radius, SDL_Color color, float alpha = 1.0f) {
        drawRoundedOutline(r, x, y, w, h, normalizedRadius(w, h, radius), color, alpha);
    }

    static void drawListRow(SDL_Renderer* r, int x, int y, int w, int h, bool active,
                            const ThemeColors& th, float alpha = 1.0f) {
        if (active) {
            fillRoundedRect(r, x, y, w, h, 7, selectionColor(th), alpha);
            drawRoundedOutline(r, x, y, w, h, 7, th.focusBorder, alpha * 0.72f);
        } else {
            fillRoundedRect(r, x + 8, y + h - 1, w - 16, 1, 0, th.cardBorder, alpha * 0.34f);
        }
    }

    static void drawChip(SDL_Renderer* r, int x, int y, int w, int h, bool active,
                         const ThemeColors& th, float alpha = 1.0f, bool focused = false) {
        if (active) fillRoundedRect(r, x, y, w, h, h / 2, selectionColor(th), alpha);
        else fillRoundedRect(r, x, y + h - 1, w, 1, 0, th.cardBorder, alpha * 0.50f);
        if (focused) drawRoundedOutline(r, x, y, w, h, h / 2, th.focusBorder, alpha * 0.92f);
    }

    static void applyDisplayPostProcess(SDL_Renderer* r, bool nightMode, int nightIntensity, int contrast) {
        if (nightMode && nightIntensity > 0) {
            float a = std::min(0.45f, (nightIntensity / 100.0f) * 0.42f);
            fillRoundedRect(r, 0, 0, 640, 480, 0, {255, 162, 68, 255}, a);
        }
        if (contrast < 100) {
            float dim = (100 - contrast) / 100.0f * 0.38f;
            fillRoundedRect(r, 0, 0, 640, 480, 0, {128, 128, 128, 255}, dim);
        } else if (contrast > 100) {
            float boost = (contrast - 100) / 50.0f * 0.14f;
            fillRoundedRect(r, 0, 0, 640, 480, 0, {0, 0, 0, 255}, boost);
        }
    }

private:
    static SDL_Color selectionColor(const ThemeColors& th) {
        const float mix = 0.14f;
        auto blend = [&](Uint8 base, Uint8 accent) -> Uint8 {
            return static_cast<Uint8>(base * (1.0f - mix) + accent * mix);
        };
        return {blend(th.cardBg.r, th.focusBorder.r), blend(th.cardBg.g, th.focusBorder.g),
                blend(th.cardBg.b, th.focusBorder.b), 255};
    }

    static int normalizedRadius(int w, int h, int requested) {
        return consistentCornerRadius(w, h, requested);
    }

    static void drawRoundedOutline(SDL_Renderer* r, int x, int y, int w, int h, int radius,
                                   SDL_Color color, float alphaMul) {
        if (!r || w <= 1 || h <= 1) return;
        const int rad = consistentCornerRadius(w, h, radius);
        SDL_BlendMode previous = SDL_BLENDMODE_NONE;
        SDL_GetRenderDrawBlendMode(r, &previous);
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        setColor(r, color, alphaMul);
        if (rad == 0) {
            SDL_Rect outline{x, y, w, h};
            SDL_RenderDrawRect(r, &outline);
            SDL_SetRenderDrawBlendMode(r, previous);
            return;
        }

        SDL_RenderDrawLine(r, x + rad, y, x + w - rad - 1, y);
        SDL_RenderDrawLine(r, x + rad, y + h - 1, x + w - rad - 1, y + h - 1);
        auto drawAA = [&](float edge, int py) {
            const float pixel = edge - 0.5f;
            const int leftPixel = static_cast<int>(std::floor(pixel));
            const float rightCoverage = pixel - leftPixel;
            const float coverages[2] = {1.0f - rightCoverage, rightCoverage};
            for (int i = 0; i < 2; ++i) {
                if (coverages[i] <= 0.0f) continue;
                SDL_SetRenderDrawColor(r, color.r, color.g, color.b,
                    static_cast<Uint8>(std::max(0.0f, std::min(255.0f, color.a * alphaMul * coverages[i]))));
                SDL_RenderDrawPoint(r, leftPixel + i, py);
            }
        };
        SDL_SetRenderDrawColor(r, color.r, color.g, color.b, static_cast<Uint8>(color.a * alphaMul));
        if (h > 2 * rad) {
            SDL_RenderDrawLine(r, x, y + rad, x, y + h - rad - 1);
            SDL_RenderDrawLine(r, x + w - 1, y + rad, x + w - 1, y + h - rad - 1);
        }
        for (int row = 1; row < rad; ++row) {
            const float dy = static_cast<float>(rad) - (static_cast<float>(row) + 0.5f);
            const float dx = std::sqrt(std::max(0.0f, static_cast<float>(rad * rad) - dy * dy));
            drawAA(static_cast<float>(x + rad) - dx, y + row);
            drawAA(static_cast<float>(x + w - rad) + dx, y + row);
            const int bottomRow = h - 1 - row;
            drawAA(static_cast<float>(x + rad) - dx, y + bottomRow);
            drawAA(static_cast<float>(x + w - rad) + dx, y + bottomRow);
        }
        SDL_SetRenderDrawBlendMode(r, previous);
    }
};

struct CachedTextTexture {
    SDL_Texture* texture = nullptr;
    int width = 0;
    int height = 0;
};

class TextTextureCache {
public:
    static constexpr size_t MAX_ENTRIES = 192;

    static CachedTextTexture get(SDL_Renderer* renderer, TTF_Font* font, const std::string& text, SDL_Color color) {
        if (!renderer || !font || text.empty()) return {};
        std::string key = std::to_string(reinterpret_cast<std::uintptr_t>(font)) + "|" +
                          std::to_string(color.r) + "," + std::to_string(color.g) + "," +
                          std::to_string(color.b) + "," + text;
        auto it = entries_.find(key);
        if (it != entries_.end()) {
            auto pos = std::find(order_.begin(), order_.end(), key);
            if (pos != order_.end()) order_.erase(pos);
            order_.push_back(key);
            return it->second;
        }

        SDL_Surface* surface = TTF_RenderUTF8_Blended(font, text.c_str(), color);
        if (!surface) {
            SDL_LogWarn(SDL_LOG_CATEGORY_RENDER, "Text render failed: %s", TTF_GetError());
            return {};
        }
        CachedTextTexture entry;
        entry.texture = SDL_CreateTextureFromSurface(renderer, surface);
        entry.width = surface->w;
        entry.height = surface->h;
        SDL_FreeSurface(surface);
        if (!entry.texture) return {};

        SDL_SetTextureBlendMode(entry.texture, SDL_BLENDMODE_BLEND);
        if (entries_.size() >= MAX_ENTRIES && !order_.empty()) {
            auto oldest = entries_.find(order_.front());
            if (oldest != entries_.end()) {
                if (oldest->second.texture) SDL_DestroyTexture(oldest->second.texture);
                entries_.erase(oldest);
            }
            order_.erase(order_.begin());
        }
        entries_[key] = entry;
        order_.push_back(key);
        return entry;
    }

    static void clear() {
        for (auto& entry : entries_) if (entry.second.texture) SDL_DestroyTexture(entry.second.texture);
        entries_.clear();
        order_.clear();
    }

private:
    static inline std::unordered_map<std::string, CachedTextTexture> entries_;
    static inline std::vector<std::string> order_;
};

inline void drawText(SDL_Renderer* r, TTF_Font* font, const std::string& text, int x, int y,
                     SDL_Color col, bool centerX = false, bool centerY = false, float alphaMul = 1.0f) {
    if (!font || text.empty()) return;
    CachedTextTexture cached = TextTextureCache::get(r, font, text, col);
    if (!cached.texture) return;
    SDL_Rect dst{centerX ? x - cached.width / 2 : x,
                 centerY ? y - cached.height / 2 : y,
                 cached.width, cached.height};
    const int luminance = (col.r * 299 + col.g * 587 + col.b * 114) / 1000;
    if (luminance > 185) {
        SDL_SetTextureColorMod(cached.texture, 0, 0, 0);
        SDL_SetTextureAlphaMod(cached.texture, static_cast<Uint8>(std::max(0.0f, std::min(255.0f, alphaMul * 80.0f))));
        SDL_Rect shadow = dst;
        shadow.x += 1;
        shadow.y += 1;
        SDL_RenderCopy(r, cached.texture, nullptr, &shadow);
    }
    SDL_SetTextureColorMod(cached.texture, col.r, col.g, col.b);
    SDL_SetTextureAlphaMod(cached.texture, static_cast<Uint8>(std::max(0.0f, std::min(255.0f, alphaMul * 255.0f))));
    SDL_RenderCopy(r, cached.texture, nullptr, &dst);
}

inline void drawMaterialIcon(SDL_Renderer* r, TTF_Font* iconFont, const std::string& name,
                             int cx, int cy, SDL_Color color, float alpha = 1.0f, int size = 22) {
    if (!iconFont) return;
    const std::string glyph = materialSymbolUtf8(name);
    if (glyph.empty()) return;
    CachedTextTexture cached = TextTextureCache::get(r, iconFont, glyph, color);
    if (!cached.texture) return;
    SDL_SetTextureColorMod(cached.texture, color.r, color.g, color.b);
    SDL_SetTextureAlphaMod(cached.texture, static_cast<Uint8>(std::max(0.0f, std::min(255.0f, alpha * 255.0f))));
    const int w = size, h = size;
    SDL_Rect dst{cx - w / 2, cy - h / 2, w, h};
    SDL_RenderCopy(r, cached.texture, nullptr, &dst);
}

inline void drawTextRight(SDL_Renderer* r, TTF_Font* font, const std::string& text, int rightX, int y,
                          SDL_Color col, float alphaMul = 1.0f) {
    if (!font || text.empty()) return;
    CachedTextTexture cached = TextTextureCache::get(r, font, text, col);
    if (!cached.texture) return;
    SDL_SetTextureColorMod(cached.texture, col.r, col.g, col.b);
    SDL_SetTextureAlphaMod(cached.texture, static_cast<Uint8>(std::max(0.0f, std::min(255.0f, alphaMul * 255.0f))));
    SDL_Rect dst{rightX - cached.width, y, cached.width, cached.height};
    SDL_RenderCopy(r, cached.texture, nullptr, &dst);
}

inline void drawTextWrapped(SDL_Renderer* r, TTF_Font* font, const std::string& text, int x, int y,
                            int maxWidth, int maxLines, SDL_Color color, float alphaMul = 1.0f) {
    if (!font || text.empty() || maxWidth <= 0 || maxLines <= 0) return;
    static std::unordered_map<std::string, std::vector<std::string>> lineCache;
    const std::string key = std::to_string(reinterpret_cast<std::uintptr_t>(font)) + ":" +
                            std::to_string(maxWidth) + ":" + text;
    auto found = lineCache.find(key);
    if (found == lineCache.end()) {
        std::istringstream input(text);
        std::vector<std::string> lines;
        std::string word, line;
        while (input >> word) {
            const std::string candidate = line.empty() ? word : line + " " + word;
            int width = 0, height = 0;
            TTF_SizeUTF8(font, candidate.c_str(), &width, &height);
            if (!line.empty() && width > maxWidth) {
                lines.push_back(line);
                line = word;
            } else {
                line = candidate;
            }
        }
        if (!line.empty()) lines.push_back(line);
        if (lineCache.size() >= 512) lineCache.clear();
        found = lineCache.emplace(key, std::move(lines)).first;
    }
    const int lineHeight = TTF_FontHeight(font);
    const int count = std::min(maxLines, static_cast<int>(found->second.size()));
    for (int i = 0; i < count; ++i)
        drawText(r, font, found->second[i], x, y + i * (lineHeight + 1), color, false, false, alphaMul);
}

} // namespace madora
