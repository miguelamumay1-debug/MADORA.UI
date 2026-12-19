// Madora flat view transition — GLSL ES 1.00 fragment stage.
// Use one normalized progress value for all view elements so their fades stay
// synchronized with the UI's grid-snapped movement.
// uProgress: 0..1; uFadeOut: 0 for fade-in, 1 for fade-out.
// Fallback: SDL_RenderCopy with matching texture alpha.
precision mediump float;

varying vec2 vUv;
uniform sampler2D uTexture;
uniform float uProgress;
uniform float uFadeOut;

void main() {
    float progress = clamp(uProgress, 0.0, 1.0);
    float opacity = mix(progress, 1.0 - progress, step(0.5, uFadeOut));
    vec4 color = texture2D(uTexture, vUv);
    gl_FragColor = vec4(color.rgb, color.a * opacity);
}
