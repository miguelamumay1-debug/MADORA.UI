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

// Solid Glass Graphic Motion:
// Hardware-cached optical glass renderer with signed-distance-field (SDF)
// edge refraction, inner bevel sheen, and diffused shadow — zero per-frame pixel loops.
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

        const float strFactor = clampf(glassStrength / 100.0f, 0.25f, 1.0f);
        const float refFactor = clampf(glassRefraction / 100.0f, 0.15f, 1.0f);
        const bool isLight = (baseTint.r + baseTint.g + baseTint.b) > 380;
        const float bodyBaseAlpha = clampf((baseTint.a / 255.0f) * (0.58f + 0.34f * strFactor), 0.12f, 0.94f);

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
                    // Diffused bottom-weighted outer shadow + subtle focus aura
                    const float sd = sdRoundedBox(px + 0.5f - cx, py + 0.5f - (cy + 2.2f));
                    if (sd > 0.0f && sd < static_cast<float>(SHADOW_PAD)) {
                        float falloff = 1.0f - (sd / static_cast<float>(SHADOW_PAD));
                        falloff = falloff * falloff;
                        if (focused) {
                            outR = borderTint.r;
                            outG = borderTint.g;
                            outB = borderTint.b;
                            outA = falloff * 0.32f;
                        } else {
                            outR = 14.0f; outG = 24.0f; outB = 44.0f;
                            outA = falloff * (isLight ? 0.14f : 0.28f);
                        }
                    }
                } else {
                    const float aa = clampf(0.75f - d, 0.0f, 1.0f);
                    const float depth = -d; // positive inside the glass

                    // Subtle diagonal frosted glass gradient
                    const float sheen = clampf(1.0f - (nx * 0.55f + ny * 0.65f), 0.0f, 1.0f);
                    float rCol = baseTint.r + (isLight ? 10.0f : 18.0f) * sheen;
                    float gCol = baseTint.g + (isLight ? 12.0f : 22.0f) * sheen;
                    float bCol = baseTint.b + (isLight ? 14.0f : 28.0f) * sheen;
                    float alpha = bodyBaseAlpha;

                    // Optical inner edge refraction (4.5px inward feather matching reference)
                    const float rimWidth = focused ? 5.2f : 4.2f;
                    if (depth < rimWidth) {
                        const float rimT = 1.0f - (depth / rimWidth);
                        const float rimGlow = rimT * rimT * refFactor;
                        const float topLight = clampf(1.15f - ny * 0.75f, 0.25f, 1.0f);
                        if (focused) {
                            rCol = rCol * (1.0f - rimGlow * 0.55f) + borderTint.r * (rimGlow * 0.55f);
                            gCol = gCol * (1.0f - rimGlow * 0.55f) + borderTint.g * (rimGlow * 0.55f);
                            bCol = bCol * (1.0f - rimGlow * 0.55f) + borderTint.b * (rimGlow * 0.55f);
                            alpha = std::max(alpha, bodyBaseAlpha + rimGlow * 0.26f);
                        } else {
                            const float edgeMix = rimGlow * (0.42f + 0.36f * topLight);
                            rCol = rCol * (1.0f - edgeMix) + borderTint.r * (edgeMix * 0.45f) + 255.0f * (edgeMix * 0.55f);
                            gCol = gCol * (1.0f - edgeMix) + borderTint.g * (edgeMix * 0.45f) + 255.0f * (edgeMix * 0.55f);
                            bCol = bCol * (1.0f - edgeMix) + borderTint.b * (edgeMix * 0.45f) + 255.0f * (edgeMix * 0.55f);
                            alpha = std::max(alpha, bodyBaseAlpha + rimGlow * 0.18f);
                        }
                    }

                    // Crisp 1.4px outer refractive rim
                    if (depth < 1.5f) {
                        const float strokeT = 1.0f - (depth / 1.5f);
                        const float strokeMix = focused ? (0.65f + 0.35f * strokeT) : (0.38f + 0.32f * strokeT);
                        rCol = rCol * (1.0f - strokeMix) + borderTint.r * strokeMix;
                        gCol = gCol * (1.0f - strokeMix) + borderTint.g * strokeMix;
                        bCol = bCol * (1.0f - strokeMix) + borderTint.b * strokeMix;
                        alpha = std::max(alpha, focused ? 0.94f : 0.78f);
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
