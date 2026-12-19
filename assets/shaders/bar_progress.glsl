// Madora flat progress shader — GLSL ES 1.00 fragment stage.
// UV contract: vUv.x runs left-to-right in [0, 1].
// Draw the outer track and snapped geometry in the UI; this shader only fills it.
// Fallback: SDL_RenderFillRect for track and fill, using the same colors.
precision mediump float;

varying vec2 vUv;
uniform float uProgress;
uniform vec4 uFillColor;
uniform vec4 uTrackColor;

void main() {
    float progress = clamp(uProgress, 0.0, 1.0);
    float filled = 1.0 - step(progress, vUv.x);
    gl_FragColor = mix(uTrackColor, uFillColor, filled);
}
