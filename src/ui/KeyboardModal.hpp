#pragma once
#include "DrawUtils.hpp"
#include "Animations.hpp"
#include "../core/AudioManager.hpp"
#include "../core/InputManager.hpp"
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

    void handleAction(NavAction act, AudioManager& audio) {
        if (!anim.active || anim.closing) return;
        const auto& rows = layout();
        switch (act) {
            case NavAction::Up:
                cursorRow = (cursorRow - 1 + (int)rows.size()) % (int)rows.size();
                cursorCol = std::min(cursorCol, (int)rows[cursorRow].size() - 1);
                audio.play("move");
                break;
            case NavAction::Down:
                cursorRow = (cursorRow + 1) % (int)rows.size();
                cursorCol = std::min(cursorCol, (int)rows[cursorRow].size() - 1);
                audio.play("move");
                break;
            case NavAction::Left:
                cursorCol = (cursorCol - 1 + (int)rows[cursorRow].size()) % (int)rows[cursorRow].size();
                audio.play("move");
                break;
            case NavAction::Right:
                cursorCol = (cursorCol + 1) % (int)rows[cursorRow].size();
                audio.play("move");
                break;
            case NavAction::A: {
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
            case NavAction::B:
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

        fillRoundedRect(r, 0, 0, 640, 480, 0, th.tintOverlay, 0.72f * a);

        int mw = static_cast<int>(544 * s);
        int mh = static_cast<int>(320 * s);
        int mx = Grid640x480::snap((640 - mw) / 2);
        int my = Grid640x480::snap((480 - mh) / 2);

        MadoraDesignEngine::drawGridPanel(r, mx, my, mw, mh, 16, false, th, a);
        drawText(r, fontMd, title, mx + 24, my + 24, th.textPrimary, false, false, a);

        MadoraDesignEngine::drawGridPanel(r, mx + 24, my + 56, mw - 48, 40, 8, true, th, a, {244, 249, 255, 245});
        std::string shown = maskInput ? std::string(text.size(), '*') : text;
        if (shown.empty()) shown = "_";
        drawText(r, fontSm, shown, mx + 40, my + 68, th.textPrimary, false, false, a);

        const auto& rows = layout();
        const int startY = my + 112;
        const int rowH = 32;
        const int keyW = 40;
        const int gap = 8;
        const int rowWidth = static_cast<int>(rows[0].size()) * keyW + (static_cast<int>(rows[0].size()) - 1) * gap;
        const int startX = Grid640x480::snap(mx + (mw - rowWidth) / 2);
        for (int row = 0; row < (int)rows.size(); ++row) {
            int cols = (int)rows[row].size();
            for (int col = 0; col < cols; ++col) {
                int kx = startX + col * (keyW + gap);
                int ky = startY + row * (rowH + gap);
                bool sel = (row == cursorRow && col == cursorCol);
                MadoraDesignEngine::drawGridPanel(r, kx, ky, keyW, rowH, 8, sel, th, a,
                                      sel ? SDL_Color{225, 242, 255, 255} : SDL_Color{252, 254, 255, 235});
                const std::string& key = rows[row][col];
                const std::string label = key == "SPACE" ? "ESP" : (key == "DEL" ? "BORR" : key);
                drawText(r, fontSm, label, kx + keyW / 2, ky + rowH / 2, th.textPrimary, true, true, a);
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
