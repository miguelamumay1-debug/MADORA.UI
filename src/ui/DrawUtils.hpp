#pragma once
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <algorithm>
#include <cmath>
#include <string>
#include <sstream>
#include <unordered_map>
#include <cstdint>
#include <vector>

namespace madora {

struct ThemeColors {
    int glassStrength = 76;
    int glassRefraction = 58;
    SDL_Color bgTop       {248, 251, 255, 255};
    SDL_Color bgBottom    {240, 246, 253, 255};
    SDL_Color gridLine    {214, 224, 236, 255};
    SDL_Color cardBg      {255, 255, 255, 218};
    SDL_Color cardBorder  {196, 216, 238, 220};
    SDL_Color focusBorder {88, 174, 248, 255};
    SDL_Color focusGlow   {120, 198, 255, 110};
    SDL_Color shadow      {115, 148, 188, 38};
    SDL_Color textPrimary {22, 26, 34, 255};
    SDL_Color textMuted   {102, 114, 130, 255};
    SDL_Color tintOverlay {236, 244, 255, 255};

    static ThemeColors light() { return ThemeColors{}; }

    static ThemeColors dark() {
        ThemeColors d;
        d.bgTop       = {18, 22, 30, 255};
        d.bgBottom    = {12, 15, 22, 255};
        d.gridLine    = {34, 42, 56, 255};
        d.cardBg      = {30, 36, 48, 218};
        d.cardBorder  = {66, 80, 104, 210};
        d.focusBorder = {96, 184, 255, 255};
        d.focusGlow   = {80, 170, 255, 115};
        d.shadow      = {0, 0, 0, 95};
        d.textPrimary = {240, 244, 250, 255};
        d.textMuted   = {150, 164, 184, 255};
        d.tintOverlay = {14, 18, 26, 255};
        return d;
    }

    static ThemeColors fromConfig(bool darkMode, int accentIdx, int bgStyleIdx, int glass = 76, int refraction = 58) {
        ThemeColors t = darkMode ? dark() : light();
        t.glassStrength = std::max(0, std::min(100, glass));
        t.glassRefraction = std::max(0, std::min(100, refraction));

        if (!darkMode) {
            if (bgStyleIdx == 1) { t.bgTop = {253, 254, 255, 255}; t.bgBottom = {249, 251, 254, 255}; }
            else if (bgStyleIdx == 2) { t.bgTop = {240, 252, 246, 255}; t.bgBottom = {226, 245, 237, 255}; t.gridLine = {206, 232, 220, 255}; }
            else if (bgStyleIdx == 3) { t.bgTop = {254, 244, 248, 255}; t.bgBottom = {248, 232, 242, 255}; t.gridLine = {234, 214, 226, 255}; }
        } else {
            if (bgStyleIdx == 1) { t.bgTop = {12, 14, 18, 255}; t.bgBottom = {8, 10, 14, 255}; }
            else if (bgStyleIdx == 2) { t.bgTop = {14, 26, 24, 255}; t.bgBottom = {10, 18, 18, 255}; }
            else if (bgStyleIdx == 3) { t.bgTop = {26, 18, 28, 255}; t.bgBottom = {16, 12, 20, 255}; }
        }

        const SDL_Color accents[] = {
            {88, 174, 248, 255},
            {78, 206, 152, 255},
            {242, 128, 168, 255},
            {158, 138, 242, 255},
            {242, 178, 84, 255}
        };
        int idx = std::max(0, std::min(4, accentIdx));
        t.focusBorder = accents[idx];
        t.focusGlow = {accents[idx].r, accents[idx].g, accents[idx].b, 115};
        return t;
    }
};

inline void setColor(SDL_Renderer* r, SDL_Color c, float alphaMul = 1.0f) {
    Uint8 a = static_cast<Uint8>(std::max(0.0f, std::min(255.0f, c.a * alphaMul)));
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, a);
}

inline void fillRoundedRect(SDL_Renderer* r, int x, int y, int w, int h, int rad, SDL_Color c, float alphaMul = 1.0f) {
    if (w <= 0 || h <= 0) return;
    if (rad <= 0) {
        setColor(r, c, alphaMul);
        SDL_Rect rect{x, y, w, h};
        SDL_RenderFillRect(r, &rect);
        return;
    }
    rad = std::min(rad, std::min(w, h) / 2);
    setColor(r, c, alphaMul);
    SDL_Rect mid{x + rad, y, w - 2 * rad, h};
    SDL_RenderFillRect(r, &mid);
    SDL_Rect left{x, y + rad, rad, h - 2 * rad};
    SDL_RenderFillRect(r, &left);
    SDL_Rect right{x + w - rad, y + rad, rad, h - 2 * rad};
    SDL_RenderFillRect(r, &right);
    for (int dy = 0; dy < rad; ++dy) {
        int dx = static_cast<int>(std::floor(std::sqrt(static_cast<double>(rad * rad - (rad - dy) * (rad - dy)))));
        SDL_RenderDrawLine(r, x + rad - dx, y + dy, x + w - rad + dx - 1, y + dy);
        SDL_RenderDrawLine(r, x + rad - dx, y + h - 1 - dy, x + w - rad + dx - 1, y + h - 1 - dy);
    }
}

class GlassCache {
public:
    static inline float sdRoundedBox(float px, float py, float bx, float by, float r) {
        float qx = std::fabs(px) - bx + r;
        float qy = std::fabs(py) - by + r;
        float outDist = std::sqrt(std::max(qx, 0.0f) * std::max(qx, 0.0f) +
                                  std::max(qy, 0.0f) * std::max(qy, 0.0f));
        float inDist = std::min(std::max(qx, qy), 0.0f);
        return outDist + inDist - r;
    }

    static void drawGlass(SDL_Renderer* r, int x, int y, int w, int h, int rad, bool focused,
                          const ThemeColors& th, float alphaMul = 1.0f, SDL_Color tintFill = {0, 0, 0, 0}) {
        if (w <= 0 || h <= 0) return;
        if (tintFill.a == 0) tintFill = th.cardBg;
        const int pad = 10;
        std::string key = std::to_string(w) + "x" + std::to_string(h) + "_r" + std::to_string(rad) +
                          "_f" + (focused ? "1" : "0") + "_" +
                          std::to_string(tintFill.r) + "_" + std::to_string(tintFill.g) + "_" + std::to_string(tintFill.b) +
                          "_a" + std::to_string(tintFill.a) +
                          "_g" + std::to_string(th.glassStrength) + "_r" + std::to_string(th.glassRefraction) +
                          "_" + std::to_string(th.focusBorder.r) + "_" + std::to_string(th.focusBorder.g);

        SDL_Texture* tex = nullptr;
        auto it = cache_.find(key);
        if (it != cache_.end()) {
            tex = it->second;
        } else {
            int tw = w + pad * 2;
            int thH = h + pad * 2;
            SDL_Surface* surf = SDL_CreateRGBSurfaceWithFormat(0, tw, thH, 32, SDL_PIXELFORMAT_RGBA32);
            if (surf) {
                Uint32* pixels = static_cast<Uint32*>(surf->pixels);
                float bx = w * 0.5f;
                float by = h * 0.5f;
                float rClamped = static_cast<float>(std::min(rad, std::min(w, h) / 2));
                SDL_Color borderCol = focused ? th.focusBorder : th.cardBorder;
                SDL_Color borderCol2 = focused ? SDL_Color{178, 108, 248, 255} : th.cardBorder;
                float borderW = focused ? 2.5f : 1.35f;

                for (int py = 0; py < thH; ++py) {
                    float fy = (py + 0.5f) - (pad + by);
                    float gradT = std::max(0.0f, std::min(1.0f, static_cast<float>(py - pad) / std::max(1, h)));
                    for (int px = 0; px < tw; ++px) {
                        float fx = (px + 0.5f) - (pad + bx);
                        float d = sdRoundedBox(fx, fy, bx, by, rClamped);

                        float dShadow = sdRoundedBox(fx, fy - 2.2f, bx, by, rClamped);
                        float outR = 0, outG = 0, outB = 0, outA = 0;

                        if (dShadow > -1.0f && dShadow < 9.0f) {
                            float sFall = std::max(0.0f, 1.0f - dShadow / 9.0f);
                            sFall = sFall * sFall;
                            if (focused) {
                                outR = th.focusGlow.r; outG = th.focusGlow.g; outB = th.focusGlow.b;
                                outA = sFall * 0.44f;
                            } else {
                                outR = th.shadow.r; outG = th.shadow.g; outB = th.shadow.b;
                                outA = sFall * 0.18f;
                            }
                        }

                        float bodyCov = std::max(0.0f, std::min(1.0f, 0.5f - d));
                        if (bodyCov > 0.0f) {
                            float topShine = std::max(0.0f, 1.0f - gradT * 1.4f) * (0.15f + 0.85f * th.glassRefraction / 100.0f);
                            float bodyR = tintFill.r * (1.0f - 0.03f * gradT);
                            float bodyG = tintFill.g * (1.0f - 0.02f * gradT);
                            float bodyB = tintFill.b;
                            float bodyA = (tintFill.a / 255.0f) * (0.12f + 0.88f * th.glassStrength / 100.0f) * (0.90f - 0.08f * gradT);

                            if (d > -2.5f && fy < 0.0f) {
                                float hi = (1.0f - std::fabs(d + 1.0f) / 1.5f) * topShine * 0.45f;
                                bodyR = std::min(255.0f, bodyR + 255.0f * hi);
                                bodyG = std::min(255.0f, bodyG + 255.0f * hi);
                                bodyB = std::min(255.0f, bodyB + 255.0f * hi);
                            }

                            float bDist = std::fabs(d + borderW * 0.5f) - borderW * 0.5f;
                            float bCov = std::max(0.0f, std::min(1.0f, 0.5f - bDist));
                            if (bCov > 0.0f) {
                                float diagT = std::max(0.0f, std::min(1.0f, (static_cast<float>(px) / tw + static_cast<float>(py) / thH) * 0.5f));
                                float br = borderCol.r * (1.0f - diagT) + borderCol2.r * diagT;
                                float bg = borderCol.g * (1.0f - diagT) + borderCol2.g * diagT;
                                float bb = borderCol.b * (1.0f - diagT) + borderCol2.b * diagT;
                                float ba = bCov * (borderCol.a / 255.0f);
                                bodyR = bodyR * (1.0f - ba) + br * ba;
                                bodyG = bodyG * (1.0f - ba) + bg * ba;
                                bodyB = bodyB * (1.0f - ba) + bb * ba;
                                bodyA = std::max(bodyA, ba);
                            }

                            outR = bodyR * bodyCov + outR * (1.0f - bodyCov);
                            outG = bodyG * bodyCov + outG * (1.0f - bodyCov);
                            outB = bodyB * bodyCov + outB * (1.0f - bodyCov);
                            outA = bodyA * bodyCov + outA * (1.0f - bodyCov);
                        }

                        Uint8 ur = static_cast<Uint8>(std::max(0.0f, std::min(255.0f, outR)));
                        Uint8 ug = static_cast<Uint8>(std::max(0.0f, std::min(255.0f, outG)));
                        Uint8 ub = static_cast<Uint8>(std::max(0.0f, std::min(255.0f, outB)));
                        Uint8 ua = static_cast<Uint8>(std::max(0.0f, std::min(255.0f, outA * 255.0f)));
                        pixels[py * (surf->pitch / 4) + px] = SDL_MapRGBA(surf->format, ur, ug, ub, ua);
                    }
                }
                tex = SDL_CreateTextureFromSurface(r, surf);
                if (tex) {
                    SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
                    cache_[key] = tex;
                }
                SDL_FreeSurface(surf);
            }
        }

        if (tex) {
            SDL_SetTextureAlphaMod(tex, static_cast<Uint8>(std::max(0.0f, std::min(255.0f, alphaMul * 255.0f))));
            SDL_Rect dst{x - pad, y - pad, w + pad * 2, h + pad * 2};
            SDL_RenderCopy(r, tex, nullptr, &dst);
        }
    }

    static void drawBackdrop(SDL_Renderer* r, const ThemeColors& th, SDL_Texture* wallpaperTex = nullptr) {
        if (wallpaperTex) {
            SDL_RenderCopy(r, wallpaperTex, nullptr, nullptr);
            fillRoundedRect(r, 0, 0, 640, 480, 0, th.bgTop, 0.22f);
            return;
        }
        if (bgTex_ && (lastBgR_ != th.bgTop.r || lastBgG_ != th.bgTop.g || lastBgB_ != th.bgTop.b)) {
            SDL_DestroyTexture(bgTex_);
            bgTex_ = nullptr;
        }
        if (!bgTex_) {
            lastBgR_ = th.bgTop.r;
            lastBgG_ = th.bgTop.g;
            lastBgB_ = th.bgTop.b;
            SDL_Surface* surf = SDL_CreateRGBSurfaceWithFormat(0, 640, 480, 32, SDL_PIXELFORMAT_RGBA32);
            if (surf) {
                Uint32* px = static_cast<Uint32*>(surf->pixels);
                for (int y = 0; y < 480; ++y) {
                    float t = static_cast<float>(y) / 479.0f;
                    bool isHLine = (y % 20 == 0);
                    for (int x = 0; x < 640; ++x) {
                        bool isVLine = (x % 20 == 0);
                        float rCol = th.bgTop.r * (1.0f - t) + th.bgBottom.r * t;
                        float gCol = th.bgTop.g * (1.0f - t) + th.bgBottom.g * t;
                        float bCol = th.bgTop.b * (1.0f - t) + th.bgBottom.b * t;

                        // Engineering graph-paper grid matching design.zip (8.png - 14.png)
                        if (isHLine || isVLine) {
                            rCol = rCol * 0.72f + th.gridLine.r * 0.28f;
                            gCol = gCol * 0.72f + th.gridLine.g * 0.28f;
                            bCol = bCol * 0.72f + th.gridLine.b * 0.28f;
                        }
                        px[y * (surf->pitch / 4) + x] = SDL_MapRGBA(surf->format,
                            static_cast<Uint8>(rCol), static_cast<Uint8>(gCol), static_cast<Uint8>(bCol), 255);
                    }
                }
                bgTex_ = SDL_CreateTextureFromSurface(r, surf);
                SDL_FreeSurface(surf);
            }
        }
        if (bgTex_) SDL_RenderCopy(r, bgTex_, nullptr, nullptr);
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

    static void clear() {
        for (auto& kv : cache_) if (kv.second) SDL_DestroyTexture(kv.second);
        cache_.clear();
        if (bgTex_) { SDL_DestroyTexture(bgTex_); bgTex_ = nullptr; }
    }

private:
    static inline std::unordered_map<std::string, SDL_Texture*> cache_;
    static inline SDL_Texture* bgTex_ = nullptr;
    static inline Uint8 lastBgR_ = 0, lastBgG_ = 0, lastBgB_ = 0;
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
