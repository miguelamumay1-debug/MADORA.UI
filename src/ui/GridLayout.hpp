#pragma once

#include <algorithm>
#include <SDL2/SDL.h>

namespace madora {

// Shared integer grid for the R36S 640x480 logical canvas.
struct Grid640x480 {
    static constexpr int Width = 640;
    static constexpr int Height = 480;
    static constexpr int Unit = 8;
    static constexpr int Safe = 16;
    static constexpr int HeaderHeight = 32;
    static constexpr int FooterHeight = 32;
    static constexpr int ContentHeight = Height - HeaderHeight - FooterHeight;

    static constexpr SDL_Rect SafeContent{Safe, HeaderHeight, Width - Safe * 2, ContentHeight};
    static constexpr SDL_Rect Header{Safe, 0, Width - Safe * 2, HeaderHeight};
    static constexpr SDL_Rect Footer{Safe, Height - FooterHeight, Width - Safe * 2, FooterHeight};

    static constexpr int snap(int value) {
        return ((value + Unit / 2) / Unit) * Unit;
    }
    static constexpr SDL_Rect rect(int x, int y, int w, int h) {
        return {snap(x), snap(y), std::max(Unit, snap(w)), std::max(Unit, snap(h))};
    }
};

} // namespace madora
