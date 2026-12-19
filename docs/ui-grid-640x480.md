# Madora UI grid — 640×480

The renderer uses a 640×480 logical canvas. The base unit is 8 px and the safe horizontal area is x=16..624. Panels, card frames, image insets, and controls snap to integer multiples of the grid; text baselines may use sub-grid coordinates to remain legible. The home carousel is clipped to its safe viewport while it animates.

## Fixed screen regions

| Region | x | y | width | height |
|---|---:|---:|---:|---:|
| Canvas | 0 | 0 | 640 | 480 |
| Safe area | 16 | 16 | 608 | 448 |
| Top bar | 0 | 0 | 640 | 32 |
| Main view | 16 | 32 | 608 | 392 |
| Home controls | 16 | 424 | 608 | 40 |

## Home view

| Component | x | y | width | height |
|---|---:|---:|---:|---:|
| Selected item type/status | 16 | 112 | 88–192 | 24 |
| Selected item title | 16 | 152 | 488 | text line |
| Play/continue action | 528 | 128 | 96 | 32 |
| Carousel viewport | 16 | 184 | 608 | 128 |
| Featured cover | 128 | 184 | 192 | 128 |
| Neighbor cover size | — | 200 | 96 | 96 |
| Library switcher | 156 | 336 | 328 | 32 |
| Home controls | 16 | 424 | 608 | 40 |

When at least four items are available, the idle carousel shows one 96×96 neighbor on the left, the 192×128 selected cover, and two 96×96 neighbors on the right, with 16 px gaps. For fewer items it shows only available entries. During a directional transition, entering/exiting cards may cross the viewport edge; clipping prevents them from drawing over the header or other controls. Images use an 8 px inset within one card frame.

## Rendering constraints

- The active SDL renderer uses flat fills and one outline pass per card, without stacked shadows, glow, or glass layers. Rounded fills and outlines share one scanline curve; card artwork inset by 8 px uses an 8 px corner radius to match the frame. Do not stack a second rounded panel behind artwork.
- Keep image geometry inside the same snapped rectangle as its frame; cap cached artwork at 256 px on its longest side.
- `assets/shaders/bar_progress.glsl` and `assets/shaders/view_transition.glsl` are flat GLSL ES source examples. They contain no gradients, blur, glow, or wipe effects. They are not compiled or attached to the current SDL_Renderer; the active rendering path uses SDL primitives and alpha copies directly.
- Keep ordering, grid snapping, and movement in the UI layout: all elements in a view transition share the same normalized progress so cards, labels, and controls enter or leave together. The progress shader only paints a solid track/fill, while the transition shader only fades texture alpha.
- A future GLES renderer must provide UV coordinates in `[0, 1]` and the uniforms documented in each shader. Do not enable shaders without a GLES context; use the SDL fallback otherwise.

## Scraper worker

See [`scraper-worker.md`](scraper-worker.md) for the worker lifecycle, local EmulationStation metadata format, and provider limitations.
