#pragma once
#include "DrawUtils.hpp"
#include "Animations.hpp"
#include "../core/AudioManager.hpp"
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <string>
#include <vector>
#include <functional>

namespace madora {

class KeyboardModal {
public:
    PopupTransition anim;
    std::string title = "Enter Text";
    std::string text;
    bool maskInput = false;
    int cursorRow = 0;
    int cursorCol = 0;
    std::function<void(const std::string&)> onSubmit;
    std::function<void()> onCancel;

    void open(const std::string& modalTitle, const std::string& initial, bool mask,
              std::function<void(const std::string&)> submitCb,
              std::function<void()> cancelCb) {
        title = modalTitle;
        text = initial;
        maskInput = mask;
        onSubmit = submitCb;
        onCancel = cancelCb;
        cursorRow = 0;
        cursorCol = 0;
        anim.open();
    }

    void handleInput(const SDL_Event& e, AudioManager& audio) {
        if (!anim.active || anim.closing) return;
        if (e.type != SDL_KEYDOWN) return;
        const auto& rows = layout();
        switch (e.key.keysym.sym) {
            case SDLK_UP:
                cursorRow = (cursorRow - 1 + (int)rows.size()) % (int)rows.size();
                cursorCol = std::min(cursorCol, (int)rows[cursorRow].size() - 1);
                audio.play("move");
                break;
            case SDLK_DOWN:
                cursorRow = (cursorRow + 1) % (int)rows.size();
                cursorCol = std::min(cursorCol, (int)rows[cursorRow].size() - 1);
                audio.play("move");
                break;
            case SDLK_LEFT:
                cursorCol = (cursorCol - 1 + (int)rows[cursorRow].size()) % (int)rows[cursorRow].size();
                audio.play("move");
                break;
            case SDLK_RIGHT:
                cursorCol = (cursorCol + 1) % (int)rows[cursorRow].size();
                audio.play("move");
                break;
            case SDLK_RETURN:
            case SDLK_z: {
                const std::string& key = rows[cursorRow][cursorCol];
                if (key == "OK") {
                    audio.play("select");
                    anim.close();
                    if (onSubmit) onSubmit(text);
                } else if (key == "DEL") {
                    if (!text.empty()) text.pop_back();
                    audio.play("back");
                } else if (key == "SPACE") {
                    text.push_back(' ');
                    audio.play("move");
                } else {
                    text += key;
                    audio.play("move");
                }
                break;
            }
            case SDLK_ESCAPE:
            case SDLK_x:
                audio.play("back");
                anim.close();
                if (onCancel) onCancel();
                break;
            default: break;
        }
    }

    void render(SDL_Renderer* r, TTF_Font* fontMd, TTF_Font* fontSm, const ThemeColors& th) {
        if (!anim.active) return;
        float a = anim.alpha();
        float s = anim.scale();

        // Soft tinted backdrop
        fillRoundedRect(r, 0, 0, 640, 480, 0, th.tintOverlay, 0.72f * a);

        int mw = static_cast<int>(540 * s);
        int mh = static_cast<int>(320 * s);
        int mx = (640 - mw) / 2;
        int my = (480 - mh) / 2;

        drawSoftShadow(r, mx, my, mw, mh, 24, th.shadow, a);
        fillRoundedRect(r, mx, my, mw, mh, 24, th.cardBg, a);
        drawRoundedRectBorder(r, mx, my, mw, mh, 24, 2, th.cardBorder, a);

        drawText(r, fontMd, title, mx + 24, my + 18, th.textPrimary);

        // Input box
        fillRoundedRect(r, mx + 24, my + 54, mw - 48, 38, 12, {240, 246, 253, 255}, a);
        drawRoundedRectBorder(r, mx + 24, my + 54, mw - 48, 38, 12, 2, th.focusBorder, a);
        std::string shown = maskInput ? std::string(text.size(), '*') : text;
        if (shown.empty()) shown = "_";
        drawText(r, fontSm, shown, mx + 36, my + 63, th.textPrimary);

        // Keys
        const auto& rows = layout();
        int startY = my + 108;
        int rowH = 42;
        for (int row = 0; row < (int)rows.size(); ++row) {
            int cols = (int)rows[row].size();
            int keyW = (mw - 48 - (cols - 1) * 6) / cols;
            for (int col = 0; col < cols; ++col) {
                int kx = mx + 24 + col * (keyW + 6);
                int ky = startY + row * (rowH + 6);
                bool sel = (row == cursorRow && col == cursorCol);
                fillRoundedRect(r, kx, ky, keyW, rowH, 10,
                    sel ? SDL_Color{215, 236, 255, 255} : SDL_Color{250, 252, 255, 255}, a);
                drawRoundedRectBorder(r, kx, ky, keyW, rowH, 10, sel ? 2 : 1,
                    sel ? th.focusBorder : th.cardBorder, a);
                drawText(r, fontSm, rows[row][col], kx + keyW / 2, ky + rowH / 2, th.textPrimary, true, true);
            }
        }
    }

private:
    static const std::vector<std::vector<std::string>>& layout() {
        static const std::vector<std::vector<std::string>> k = {
            {"1","2","3","4","5","6","7","8","9","0"},
            {"q","w","e","r","t","y","u","i","o","p"},
            {"a","s","d","f","g","h","j","k","l","-"},
            {"z","x","c","v","b","n","m","SPACE","DEL","OK"}
        };
        return k;
    }
};

} // namespace madora
