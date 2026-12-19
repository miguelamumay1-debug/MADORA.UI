// GLSL ES 1.00 fragment shader for a single-pass progress/volume/battery bar.
// Vertex contract: varying vec2 vUv in [0,1]. CPU fallback: two SDL solid rects.
precision mediump float;
varying vec2 vUv;
uniform float uProgress;
uniform vec4 uFillStart;
uniform vec4 uFillEnd;
uniform vec4 uTrackColor;

void main() {
    float progress = clamp(uProgress, 0.0, 1.0);
    float filled = step(vUv.x, progress);
    float gradient = clamp(vUv.x / max(progress, 0.001), 0.0, 1.0);
    vec4 fillColor = mix(uFillStart, uFillEnd, gradient);
    gl_FragColor = mix(uTrackColor, fillColor, filled);
}
