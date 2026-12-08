#pragma once
#include <SDL2/SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <list>
#include <sstream>
#include <string>
#include <unordered_map>

namespace madora {

// Soft, restrained glass surfaces. The SDF is baked once and cached; keep the
// treatment subtle so it remains readable and inexpensive on RK3326 devices.
class SolidGlassEngine {
public:
    static constexpr size_t MAX_CACHED = 72;
    static constexpr int SHADOW_PAD = 6;

    static void draw(SDL_Renderer* renderer, int x, int y, int w, int h, int radius,
                     bool focused, SDL_Color baseTint, SDL_Color borderTint,
                     int glassStrength, int glassRefraction, float alphaMul = 1.0f) {
        if (!renderer || w <= 2 || h <= 2 || alphaMul <= 0.01f) return;
        const int r = std::max(2, std::min(radius, std::min(w, h) / 2));

        std::ostringstream keyStream;
        keyStream << w << 'x' << h << 'r' << r << (focused ? 'F' : 'N')
                  << static_cast<int>(baseTint.r) << ',' << static_cast<int>(baseTint.g) << ','
                  << static_cast<int>(baseTint.b) << ',' << static_cast<int>(baseTint.a) << ':'
                  << static_cast<int>(borderTint.r) << ',' << static_cast<int>(borderTint.g) << ','
                  << static_cast<int>(borderTint.b) << ':'
                  << glassStrength << ':' << glassRefraction;
        const std::string key = keyStream.str();

        SDL_Texture* tex = getOrBake(renderer, key, w, h, r, focused, baseTint, borderTint, glassStrength, glassRefraction);
        if (!tex) return;

        SDL_SetTextureAlphaMod(tex, static_cast<Uint8>(255.0f * std::max(0.0f, std::min(1.0f, alphaMul))));
        SDL_Rect dst{x - SHADOW_PAD, y - SHADOW_PAD, w + SHADOW_PAD * 2, h + SHADOW_PAD * 2};
        SDL_RenderCopy(renderer, tex, nullptr, &dst);
        SDL_SetTextureAlphaMod(tex, 255);
    }

    static void clear() {
        for (auto& kv : cache_) {
            if (kv.second.tex) SDL_DestroyTexture(kv.second.tex);
        }
        cache_.clear();
        lru_.clear();
    }

private:
    struct Entry {
        SDL_Texture* tex = nullptr;
        std::list<std::string>::iterator lruIt;
    };

    static inline std::unordered_map<std::string, Entry> cache_;
    static inline std::list<std::string> lru_;

    static inline float clampf(float v, float lo, float hi) {
        return v < lo ? lo : (v > hi ? hi : v);
    }

    static SDL_Texture* getOrBake(SDL_Renderer* renderer, const std::string& key,
                                  int w, int h, int radius, bool focused,
                                  SDL_Color baseTint, SDL_Color borderTint,
                                  int glassStrength, int glassRefraction) {
        auto it = cache_.find(key);
        if (it != cache_.end()) {
            lru_.splice(lru_.begin(), lru_, it->second.lruIt);
            return it->second.tex;
        }

        const int tw = w + SHADOW_PAD * 2;
        const int th = h + SHADOW_PAD * 2;
        SDL_Surface* surf = SDL_CreateRGBSurfaceWithFormat(0, tw, th, 32, SDL_PIXELFORMAT_RGBA32);
        if (!surf) return nullptr;

        const float halfW = w * 0.5f;
        const float halfH = h * 0.5f;
        const float rad = static_cast<float>(radius);
        const float cx = SHADOW_PAD + halfW;
        const float cy = SHADOW_PAD + halfH;
        const float bx = halfW - rad;
        const float by = halfH - rad;

        const float strFactor = clampf(glassStrength / 100.0f, 0.0f, 1.0f);
        const float refFactor = clampf(glassRefraction / 100.0f, 0.0f, 1.0f);
        const bool isLight = (baseTint.r + baseTint.g + baseTint.b) > 380;
        const float bodyBaseAlpha = clampf((baseTint.a / 255.0f) * (0.18f + 0.20f * strFactor), 0.06f, 0.52f);

        auto sdRoundedBox = [&](float px, float py) -> float {
            float dx = std::fabs(px) - bx;
            float dy = std::fabs(py) - by;
            float ox = std::max(dx, 0.0f);
            float oy = std::max(dy, 0.0f);
            return std::sqrt(ox * ox + oy * oy) + std::min(std::max(dx, dy), 0.0f) - rad;
        };

        Uint32* pixels = static_cast<Uint32*>(surf->pixels);
        const int pitchPx = surf->pitch / 4;

        for (int py = 0; py < th; ++py) {
            const float ny = static_cast<float>(py) / static_cast<float>(th);
            for (int px = 0; px < tw; ++px) {
                const float nx = static_cast<float>(px) / static_cast<float>(tw);
                const float d = sdRoundedBox(px + 0.5f - cx, py + 0.5f - cy);

                float outR = 0.0f, outG = 0.0f, outB = 0.0f, outA = 0.0f;

                if (d > 0.7f) {
                    // Small neutral shadow; never add a bright focus halo.
                    if (d < static_cast<float>(SHADOW_PAD)) {
                        float falloff = 1.0f - (d / static_cast<float>(SHADOW_PAD));
                        falloff = falloff * falloff;
                        outR = 24.0f; outG = 34.0f; outB = 48.0f;
                        outA = falloff * (isLight ? 0.09f : 0.16f);
                    }
                } else {
                    const float aa = clampf(0.75f - d, 0.0f, 1.0f);
                    const float depth = -d; // positive inside the glass

                    // Barely visible top sheen, with no refractive banding.
                    const float sheen = clampf(1.0f - (nx * 0.25f + ny * 0.42f), 0.0f, 1.0f) * (0.06f + 0.08f * refFactor);
                    float rCol = baseTint.r + 255.0f * sheen;
                    float gCol = baseTint.g + 255.0f * sheen;
                    float bCol = baseTint.b + 255.0f * sheen;
                    float alpha = bodyBaseAlpha;

                    // A fine quiet outline for separation. Focus changes color, not glow.
                    if (depth < 1.0f) {
                        const float strokeMix = focused ? 0.34f : 0.16f;
                        rCol = rCol * (1.0f - strokeMix) + borderTint.r * strokeMix;
                        gCol = gCol * (1.0f - strokeMix) + borderTint.g * strokeMix;
                        bCol = bCol * (1.0f - strokeMix) + borderTint.b * strokeMix;
                        alpha = std::max(alpha, focused ? 0.38f : 0.20f);
                    }

                    outR = clampf(rCol, 0.0f, 255.0f);
                    outG = clampf(gCol, 0.0f, 255.0f);
                    outB = clampf(bCol, 0.0f, 255.0f);
                    outA = clampf(alpha * aa, 0.0f, 1.0f);
                }

                pixels[py * pitchPx + px] = SDL_MapRGBA(
                    surf->format,
                    static_cast<Uint8>(outR),
                    static_cast<Uint8>(outG),
                    static_cast<Uint8>(outB),
                    static_cast<Uint8>(outA * 255.0f)
                );
            }
        }

        SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
        SDL_FreeSurface(surf);
        if (!tex) return nullptr;
        SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);

        while (cache_.size() >= MAX_CACHED && !lru_.empty()) {
            const std::string& oldestKey = lru_.back();
            auto oldIt = cache_.find(oldestKey);
            if (oldIt != cache_.end()) {
                if (oldIt->second.tex) SDL_DestroyTexture(oldIt->second.tex);
                cache_.erase(oldIt);
            }
            lru_.pop_back();
        }
        lru_.push_front(key);
        cache_[key] = Entry{tex, lru_.begin()};
        return tex;
    }
};

} // namespace madora
