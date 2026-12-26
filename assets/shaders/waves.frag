#version 330
// Fluid Waves (FR-003): layered sine interference + procedural fbm domain
// distortion, luminous gradient bands with crest glow and a soft vignette.
// Seamless loop: every time-dependent term is an integer harmonic of the
// loop phase, and the distortion samples the noise field along a circle in
// noise-space (period = 12 s at speed 1). Visual target: overlapping
// luminous wave bands with depth.
out vec4 finalColor;

uniform float u_time;        // simulation seconds (speed-scaled on the CPU)
uniform float u_intensity;   // extras[0] * density analog
uniform int u_layers;        // extras[1], 2..8
uniform float u_distortion;  // extras[2]
uniform vec3 u_primary;
uniform vec3 u_secondary;
uniform vec3 u_background;
uniform ivec2 u_resolution;

const float TAU = 6.28318530718;
const float LOOP = 12.0;

float hash21(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

float vnoise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f);
    float a = hash21(i);
    float b = hash21(i + vec2(1.0, 0.0));
    float c = hash21(i + vec2(0.0, 1.0));
    float d = hash21(i + vec2(1.0, 1.0));
    return mix(mix(a, b, u.x), mix(c, d, u.x), u.y);
}

float fbm(vec2 p) {
    return 0.65 * vnoise(p) + 0.35 * vnoise(p * 2.13 + 31.7);
}

void main() {
    float ph = mod(u_time * (TAU / LOOP), TAU);  // exact loop wrap
    // UV from gl_FragCoord (framebuffer space): avoids the 2D batch's vertex
    // texcoord attribute path, whose binding does not reliably follow a custom
    // shader program on VAO hardware (verified empirically in U4 smoke).
    vec2 uv = gl_FragCoord.xy / vec2(u_resolution);

    // Aspect-correct centered coords, ~3 cells tall.
    vec2 p = (uv - 0.5) * vec2(u_resolution.x / float(u_resolution.y), 1.0) * 3.0;

    // Procedural distortion: noise sampled along a circle in noise-space, so
    // the warp itself loops seamlessly.
    vec2 loop_xy = vec2(cos(ph), sin(ph));
    float distort = fbm(p * 1.4 + loop_xy * 0.9) - 0.5;
    p += distort * u_distortion * 1.6;

    // Layered interference: golden-angle direction spread, integer harmonics.
    float wave = 0.0;
    float crest = 0.0;
    float wsum = 0.0;
    for (int i = 0; i < 8; ++i) {
        if (i >= u_layers) break;
        float fi = float(i);
        float ang = fi * 2.39996323;
        vec2 dir = vec2(cos(ang), sin(ang));
        float freq = 1.6 + fi * 1.35;
        float harm = fi + 1.0;  // integer -> exact loop
        float v = sin(dot(p, dir) * freq + harm * ph + fi * 1.7);
        float w = 1.0 / (1.0 + fi * 0.7);  // low layers dominate the structure
        wave += v * w;
        crest += pow(max(v, 0.0), 3.0) * w;
        wsum += w;
    }
    wave /= wsum;
    crest /= wsum;

    // Luminous gradient: background -> primary -> secondary, band-shaped.
    float t = clamp(0.5 + 0.5 * wave * (0.6 + 0.8 * u_intensity), 0.0, 1.0);
    vec3 col = mix(u_background, u_primary, smoothstep(0.15, 0.62, t));
    col = mix(col, u_secondary, smoothstep(0.55, 0.95, t));

    // Crest glow with a slowly cycling hue between the two palette colors.
    vec3 glow = mix(u_primary, u_secondary, 0.5 + 0.5 * sin(ph + 1.0));
    col += glow * crest * (0.35 * u_intensity);

    // Depth: gentle vignette so the bands read as luminous, not flat.
    float vign = smoothstep(1.25, 0.35, length(uv - 0.5) * 1.6);
    col *= 0.55 + 0.45 * vign;

    finalColor = vec4(col, 1.0);
}