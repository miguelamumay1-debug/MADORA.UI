#pragma once
// Shared with preview/app.js, which reads these constants at startup.
namespace madora::motion {
inline constexpr int ActiveX = 128;
inline constexpr int CarouselY = 184;
inline constexpr int ActiveWidth = 192;
inline constexpr int ActiveHeight = 128;
inline constexpr int MiniSize = 96;
inline constexpr int Gap = 16;
inline constexpr float SlideStiffness = 1450.0f;
inline constexpr float SlideDamping = 72.0f;
// RGB values also used by the browser preview.
inline constexpr int Color_snes = 0x604fc9;
inline constexpr int Color_gba = 0x279cc8;
inline constexpr int Color_nds = 0x4685c8;
inline constexpr int Color_ps1 = 0x9c627e;
inline constexpr int Color_psp = 0x516da4;
inline constexpr int Color_n64 = 0xbd7853;
}
