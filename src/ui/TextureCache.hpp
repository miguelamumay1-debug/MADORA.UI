#pragma once
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <algorithm>
#include <string>
#include <unordered_map>
#include <vector>
#include <cstdint>
#include <cmath>

namespace madora {

class TextureCache {
public:
    static constexpr size_t MAX_CACHED_TEXTURES = 42; // Keep RAM lean on 1GB RK3326

    SDL_Texture* get(SDL_Renderer* r, const std::string& path) {
        if (path.empty()) return nullptr;
        auto it = cache_.find(path);
        if (it != cache_.end()) {
            auto pos = std::find(lruOrder_.begin(), lruOrder_.end(), path);
            if (pos != lruOrder_.end()) lruOrder_.erase(pos);
            lruOrder_.push_back(path);
            return it->second;
        }

        if (cache_.size() >= MAX_CACHED_TEXTURES && !lruOrder_.empty()) {
            std::string oldest = lruOrder_.front();
            lruOrder_.erase(lruOrder_.begin());
            auto oldIt = cache_.find(oldest);
            if (oldIt != cache_.end()) {
                if (oldIt->second) SDL_DestroyTexture(oldIt->second);
                cache_.erase(oldIt);
            }
        }

        SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "best");
        SDL_Texture* tex = IMG_LoadTexture(r, path.c_str());
        if (tex) {
            SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
            cache_[path] = tex;
            lruOrder_.push_back(path);
        }
        return tex;
    }

    SDL_Texture* getRounded(SDL_Renderer* r, const std::string& path, float radiusRatio, int maxDimension = 0) {
        if (path.empty()) return nullptr;
        const int radiusKey = std::max(0, std::min(50, static_cast<int>(radiusRatio * 100.0f)));
        const std::string key = path + "|rounded:" + std::to_string(radiusKey) +
                                (maxDimension > 0 ? "|preview:" + std::to_string(maxDimension) : "");
        auto found = cache_.find(key);
        if (found != cache_.end()) {
            auto pos = std::find(lruOrder_.begin(), lruOrder_.end(), key);
            if (pos != lruOrder_.end()) lruOrder_.erase(pos);
            lruOrder_.push_back(key);
            return found->second;
        }
        if (cache_.size() >= MAX_CACHED_TEXTURES && !lruOrder_.empty()) {
            const std::string oldest = lruOrder_.front(); lruOrder_.erase(lruOrder_.begin());
            auto old = cache_.find(oldest);
            if (old != cache_.end()) { if (old->second) SDL_DestroyTexture(old->second); cache_.erase(old); }
        }
        SDL_Surface* loaded = IMG_Load(path.c_str());
        if (!loaded) return nullptr;
        // Lock-screen covers are displayed as small previews. Downsample before
        // corner masking so large box art does not stall the first frame or
        // occupy megabytes in the handheld's texture cache.
        if (maxDimension > 0 && std::max(loaded->w, loaded->h) > maxDimension) {
            const float scale = static_cast<float>(maxDimension) / std::max(loaded->w, loaded->h);
            const int width = std::max(1, static_cast<int>(loaded->w * scale));
            const int height = std::max(1, static_cast<int>(loaded->h * scale));
            SDL_Surface* preview = SDL_CreateRGBSurfaceWithFormat(0, width, height, 32, SDL_PIXELFORMAT_RGBA32);
            if (preview) {
                SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "best");
                SDL_BlitScaled(loaded, nullptr, preview, nullptr);
                SDL_FreeSurface(loaded);
                loaded = preview;
            }
        }
        SDL_Surface* rgba = SDL_ConvertSurfaceFormat(loaded, SDL_PIXELFORMAT_RGBA32, 0);
        SDL_FreeSurface(loaded);
        if (!rgba) return nullptr;
        if (SDL_MUSTLOCK(rgba) && SDL_LockSurface(rgba) != 0) { SDL_FreeSurface(rgba); return nullptr; }
        const float radius = std::min(rgba->w, rgba->h) * (radiusKey / 100.0f);
        const float halfW = rgba->w * 0.5f, halfH = rgba->h * 0.5f;
        const float cornerX = std::max(0.0f, halfW - radius);
        const float cornerY = std::max(0.0f, halfH - radius);
        for (int y = 0; y < rgba->h; ++y) {
            auto* row = reinterpret_cast<Uint32*>(static_cast<Uint8*>(rgba->pixels) + y * rgba->pitch);
            for (int x = 0; x < rgba->w; ++x) {
                const float qx = std::fabs((x + 0.5f) - halfW) - cornerX;
                const float qy = std::fabs((y + 0.5f) - halfH) - cornerY;
                const float outsideX = std::max(qx, 0.0f), outsideY = std::max(qy, 0.0f);
                const float distance = std::sqrt(outsideX * outsideX + outsideY * outsideY) +
                                       std::min(std::max(qx, qy), 0.0f) - radius;
                const float coverage = std::max(0.0f, std::min(1.0f, 0.5f - distance));
                if (coverage < 0.999f) {
                    Uint8 red, green, blue, alpha;
                    SDL_GetRGBA(row[x], rgba->format, &red, &green, &blue, &alpha);
                    row[x] = SDL_MapRGBA(rgba->format, red, green, blue,
                        static_cast<Uint8>(std::round(alpha * coverage)));
                }
            }
        }
        if (SDL_MUSTLOCK(rgba)) SDL_UnlockSurface(rgba);
        SDL_Texture* texture = SDL_CreateTextureFromSurface(r, rgba);
        SDL_FreeSurface(rgba);
        if (texture) {
            SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
            cache_[key] = texture;
            lruOrder_.push_back(key);
        }
        return texture;
    }

    SDL_Texture* getBlurred(SDL_Renderer* r, const std::string& path, int maxDimension = 160) {
        if (path.empty()) return nullptr;
        const std::string key = path + "|soft-blur:" + std::to_string(maxDimension);
        auto found = cache_.find(key);
        if (found != cache_.end()) {
            auto pos = std::find(lruOrder_.begin(), lruOrder_.end(), key);
            if (pos != lruOrder_.end()) lruOrder_.erase(pos);
            lruOrder_.push_back(key);
            return found->second;
        }
        if (cache_.size() >= MAX_CACHED_TEXTURES && !lruOrder_.empty()) {
            const std::string oldest = lruOrder_.front();
            lruOrder_.erase(lruOrder_.begin());
            auto old = cache_.find(oldest);
            if (old != cache_.end()) {
                if (old->second) SDL_DestroyTexture(old->second);
                cache_.erase(old);
            }
        }

        SDL_Surface* loaded = IMG_Load(path.c_str());
        if (!loaded) return nullptr;
        const float scale = std::min(1.0f, maxDimension / static_cast<float>(std::max(loaded->w, loaded->h)));
        const int width = std::max(1, static_cast<int>(std::lround(loaded->w * scale)));
        const int height = std::max(1, static_cast<int>(std::lround(loaded->h * scale)));
        SDL_Surface* small = SDL_CreateRGBSurfaceWithFormat(0, width, height, 32, SDL_PIXELFORMAT_RGBA32);
        if (!small) { SDL_FreeSurface(loaded); return nullptr; }
        SDL_BlitScaled(loaded, nullptr, small, nullptr);
        SDL_FreeSurface(loaded);
        SDL_Surface* rgba = SDL_ConvertSurfaceFormat(small, SDL_PIXELFORMAT_RGBA32, 0);
        SDL_FreeSurface(small);
        if (!rgba) return nullptr;
        if (SDL_MUSTLOCK(rgba) && SDL_LockSurface(rgba) != 0) { SDL_FreeSurface(rgba); return nullptr; }

        const int pixelCount = rgba->w * rgba->h;
        std::vector<Uint32> source(static_cast<size_t>(pixelCount));
        std::vector<Uint32> blurred(static_cast<size_t>(pixelCount));
        for (int y = 0; y < rgba->h; ++y) {
            const auto* row = reinterpret_cast<const Uint32*>(static_cast<const Uint8*>(rgba->pixels) + y * rgba->pitch);
            std::copy_n(row, rgba->w, source.data() + y * rgba->w);
        }
        constexpr int kernel[3] = {1, 2, 1};
        for (int y = 0; y < rgba->h; ++y) {
            for (int x = 0; x < rgba->w; ++x) {
                unsigned int red = 0, green = 0, blue = 0, alpha = 0;
                for (int ky = -1; ky <= 1; ++ky) {
                    const int sy = std::max(0, std::min(rgba->h - 1, y + ky));
                    for (int kx = -1; kx <= 1; ++kx) {
                        const int sx = std::max(0, std::min(rgba->w - 1, x + kx));
                        Uint8 pr, pg, pb, pa;
                        SDL_GetRGBA(source[static_cast<size_t>(sy) * rgba->w + sx], rgba->format, &pr, &pg, &pb, &pa);
                        const unsigned int weight = kernel[ky + 1] * kernel[kx + 1];
                        red += pr * weight; green += pg * weight; blue += pb * weight; alpha += pa * weight;
                    }
                }
                blurred[static_cast<size_t>(y) * rgba->w + x] = SDL_MapRGBA(rgba->format,
                    static_cast<Uint8>(red / 16), static_cast<Uint8>(green / 16),
                    static_cast<Uint8>(blue / 16), static_cast<Uint8>(alpha / 16));
            }
        }
        for (int y = 0; y < rgba->h; ++y) {
            auto* row = reinterpret_cast<Uint32*>(static_cast<Uint8*>(rgba->pixels) + y * rgba->pitch);
            std::copy_n(blurred.data() + y * rgba->w, rgba->w, row);
        }
        if (SDL_MUSTLOCK(rgba)) SDL_UnlockSurface(rgba);

        SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "best");
        SDL_Texture* texture = SDL_CreateTextureFromSurface(r, rgba);
        SDL_FreeSurface(rgba);
        if (texture) {
            SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
            cache_[key] = texture;
            lruOrder_.push_back(key);
        }
        return texture;
    }

    void clear() {
        for (auto& kv : cache_) {
            if (kv.second) SDL_DestroyTexture(kv.second);
        }
        cache_.clear();
        lruOrder_.clear();
    }

private:
    std::unordered_map<std::string, SDL_Texture*> cache_;
    std::vector<std::string> lruOrder_;
};

} // namespace madora
