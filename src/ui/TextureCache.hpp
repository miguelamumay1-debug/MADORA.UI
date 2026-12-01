#pragma once
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <string>
#include <unordered_map>

namespace madora {

class TextureCache {
public:
    SDL_Texture* get(SDL_Renderer* r, const std::string& path) {
        if (path.empty()) return nullptr;
        auto it = cache_.find(path);
        if (it != cache_.end()) return it->second;

        SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
        SDL_Texture* tex = IMG_LoadTexture(r, path.c_str());
        if (tex) {
            SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
            cache_[path] = tex;
        }
        return tex;
    }

    void clear() {
        for (auto& kv : cache_) {
            if (kv.second) SDL_DestroyTexture(kv.second);
        }
        cache_.clear();
    }

private:
    std::unordered_map<std::string, SDL_Texture*> cache_;
};

} // namespace madora
