#pragma once
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <string>
#include <unordered_map>
#include <vector>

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

        SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
        SDL_Texture* tex = IMG_LoadTexture(r, path.c_str());
        if (tex) {
            SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
            cache_[path] = tex;
            lruOrder_.push_back(path);
        }
        return tex;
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
