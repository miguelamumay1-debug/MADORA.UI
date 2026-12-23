#pragma once
#include <algorithm>
#include <cmath>
// Shared with preview/app.js, which reads these constants at startup.
namespace madora::motion {
inline constexpr int ActiveX = 128;
inline constexpr int CarouselY = 184;
inline constexpr int ActiveWidth = 192;
inline constexpr int ActiveHeight = 128;
inline constexpr int MiniSize = 96;
inline constexpr int Gap = 16;
inline constexpr float SlideStiffness = 1700.0f;
inline constexpr float SlideDamping = 52.0f;
inline constexpr int SettingsLeft = 16;
inline constexpr int SettingsLeftWidth = 192;
inline constexpr int SettingsRight = 224;
inline constexpr int SettingsRightWidth = 400;
inline constexpr int SettingsTop = 48;
inline constexpr int SettingsHeight = 384;
inline constexpr int SettingsCategoryY = 104;
inline constexpr int SettingsCategoryStep = 40;
inline constexpr int SettingsOptionY = 120;
inline constexpr int SettingsOptionStep = 48;
// Continuous selection camera. Retargeting preserves velocity.
struct CarouselMotion {
    float position = 0.0f;
    float target = 0.0f;
    float velocity = 0.0f;
    void snap(float value) { position = target = value; velocity = 0.0f; }
    void update(float dt) {
        const float error = position - target;
        if (std::fabs(error) < 0.0005f && std::fabs(velocity) < 0.01f) {
            snap(target);
            return;
        }
        const float omega = std::sqrt(SlideStiffness - SlideDamping * SlideDamping / 4.0f);
        const float t = std::min(0.05f, std::max(0.0f, dt));
        const float decay = std::exp(-SlideDamping * t / 2.0f);
        const float c = std::cos(omega * t), s = std::sin(omega * t);
        position = target + decay * (error * c + (velocity + SlideDamping * error / 2.0f) * s / omega);
        velocity = decay * (velocity * c - (SlideDamping * velocity / 2.0f + SlideStiffness * error) * s / omega);
    }
};
inline int slotX(int n) {
    return n == 0 ? ActiveX : n < 0 ? ActiveX + n * (MiniSize + Gap)
        : ActiveX + ActiveWidth + Gap + (n - 1) * (MiniSize + Gap);
}
struct CarouselCard { float x, y, w, h; };
inline CarouselCard cardAt(int slot, float fraction, int y) {
    const float shape = (slot == 0 ? 1.0f - fraction : 0.0f) + (slot == 1 ? fraction : 0.0f);
    const float h = MiniSize + (ActiveHeight - MiniSize) * shape;
    return {slotX(slot) + (slotX(slot - 1) - slotX(slot)) * fraction,
            y + (ActiveHeight - h) / 2.0f, MiniSize + (ActiveWidth - MiniSize) * shape, h};
}
// RGB values also used by the browser preview.
inline constexpr int Color_snes = 0x604fc9;
inline constexpr int Color_gba = 0x279cc8;
inline constexpr int Color_nds = 0x4685c8;
inline constexpr int Color_ps1 = 0x9c627e;
inline constexpr int Color_psp = 0x516da4;
inline constexpr int Color_n64 = 0xbd7853;
}
