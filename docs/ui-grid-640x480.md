# Madora UI grid — 640×480

All logical coordinates are integer pixels on a 640×480 canvas. The base layout unit is 8 px; card and list geometry snaps to this grid. Animation progress may be fractional, but its rendered rectangles are rounded to integer pixels. SDL's logical renderer scales the canvas to the panel without changing the layout.

## Fixed regions

| Region | x | y | width | height |
|---|---:|---:|---:|---:|
| Safe area | 16 | 0 | 608 | 480 |
| Header | 16 | 0 | 608 | 32 |
| Main content | 16 | 32 | 608 | 416 |
| Footer | 16 | 448 | 608 | 32 |

The outer safe margin is 16 px on every side. The content area excludes the fixed header and footer. Card padding is 8 or 16 px; component gaps are 8 or 16 px. Text baselines may sit between grid lines for legibility, while their containing geometry stays grid-aligned.

## Home view

| Component | x | y | width | height |
|---|---:|---:|---:|---:|
| Recent games label | 16 | 40 | 608 | 24 |
| Featured cover | 16 | 72 | 192 | 128 |
| Recent cover 1 | 216 | 72 | 128 | 128 |
| Recent cover 2 | 352 | 72 | 128 | 128 |
| Recent cover 3 | 488 | 72 | 128 | 128 |
| Selected game title/details | 16 | 208 | 496 | 48 |
| Play/continue action | 520 | 216 | 96 | 32 |
| Library filters | 16 | 272 | 608 | 32 |
| Library heading | 16 | 320 | 608 | 24 |
| Four library tiles | 16 | 352 | 600 | 64 |

The four library tiles are each 144×64 px with 8 px gaps. Continue the list vertically in 64 px rows with an 8 px gap and clip it to the main content viewport.

## Rendering constraints

- Prefer flat fills and one outline pass. Avoid stacked translucent card layers and per-frame texture readbacks.
- `assets/shaders/bar_progress.glsl` and `assets/shaders/view_transition.glsl` are optional GLES 2.0-compatible effects. SDL solid rectangles and alpha copies are the required fallback when no GLES context or shader compiler is available.
- Keep transitions at or below 120 ms. Do not enable a shader unless the renderer has an OpenGL ES context; SDL_Renderer must keep using its CPU/GPU accelerated primitive path.
- Artwork uses aspect-fit or crop inside a grid-aligned rounded clip; never draw a second rounded panel behind an already framed cover.
