#pragma once
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <algorithm>
#include <string>
#include <unordered_map>
#include <vector>
#include <cstdint>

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
        const float left = radius, right = rgba->w - radius - 1.0f;
        const float top = radius, bottom = rgba->h - radius - 1.0f;
        for (int y = 0; y < rgba->h; ++y) {
            auto* row = reinterpret_cast<Uint32*>(static_cast<Uint8*>(rgba->pixels) + y * rgba->pitch);
            for (int x = 0; x < rgba->w; ++x) {
                const float px = static_cast<float>(x), py = static_cast<float>(y);
                const float cx = std::max(left, std::min(px, right));
                const float cy = std::max(top, std::min(py, bottom));
                const float dx = px - cx, dy = py - cy;
                if (dx * dx + dy * dy > radius * radius) {
                    Uint8 red, green, blue, alpha;
                    SDL_GetRGBA(row[x], rgba->format, &red, &green, &blue, &alpha);
                    row[x] = SDL_MapRGBA(rgba->format, red, green, blue, 0);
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
