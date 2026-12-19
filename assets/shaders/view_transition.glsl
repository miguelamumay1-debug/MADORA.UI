// GLSL ES 1.00 fragment shader for a short fade or directional wipe.
// CPU fallback: SDL_RenderCopy + a solid alpha rectangle.
precision mediump float;
varying vec2 vUv;
uniform sampler2D uTexture;
uniform float uProgress;
uniform vec2 uDirection;
uniform float uWipe;

void main() {
    float progress = clamp(uProgress, 0.0, 1.0);
    vec4 color = texture2D(uTexture, vUv);
    float axis = dot(vUv, normalize(uDirection));
    float edge = mix(0.0, axis, clamp(uWipe, 0.0, 1.0));
    float visible = mix(progress, step(edge, progress), clamp(uWipe, 0.0, 1.0));
    gl_FragColor = vec4(color.rgb, color.a * visible);
}
