#version 330
// Aurora (FR-004): multiple flowing light curtains driven by fbm noise, with
// horizontal sway, vertical drift, layered translucent additive gradients,
// fine ray striations, a soft bloom rolloff, and a faint periodic starfield
// over a deep-space background. Visual target: night-sky aurora ribbons with
// soft bloom. All time terms are harmonics of the loop phase (period 24 s),
// so the sky evolves without seams.
out vec4 finalColor;

uniform float u_time;        // simulation seconds (speed-scaled on the CPU)
uniform int u_curtains;      // extras[0], 2..8
uniform float u_glow;        // extras[1] * density analog
uniform float u_distortion;  // extras[2]
uniform vec3 u_primary;
uniform vec3 u_secondary;
uniform vec3 u_background;
uniform ivec2 u_resolution;

const float TAU = 6.28318530718;
const float LOOP = 24.0;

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
    return 0.6 * vnoise(p) + 0.3 * vnoise(p * 2.13 + 17.3) + 0.1 * vnoise(p * 4.7 + 43.1);
}

// Sparse deterministic stars; twinkle is a loop harmonic so the sky repeats.
float starfield(vec2 uv) {
    vec2 g = uv * vec2(u_resolution.x / 9.0, u_resolution.y / 9.0);
    vec2 id = floor(g);
    float h = hash21(id);
    if (h < 0.994) return 0.0;
    float d = length(fract(g) - 0.5);
    float tw = 0.6 + 0.4 * sin(u_time * (TAU / LOOP) * 3.0 + h * 97.0);
    return smoothstep(0.32, 0.0, d) * tw * (h - 0.994) * 160.0;
}

void main() {
    float ph = mod(u_time * (TAU / LOOP), TAU);
    // UV from gl_FragCoord (framebuffer space); see waves.frag for why the
    // batch texcoord attribute path is avoided.
    vec2 uv = gl_FragCoord.xy / vec2(u_resolution);
    vec2 loop_xy = vec2(cos(ph), sin(ph));

    vec3 col = u_background;
    col += vec3(0.72, 0.80, 1.0) * starfield(uv) * 0.55;

    // Soft horizon atmosphere behind the curtains (depth).
    float horizon = exp(-pow((uv.y - 0.55) * 2.6, 2.0));
    col += mix(u_background, u_primary, 0.35) * horizon * 0.10;

    for (int i = 0; i < 8; ++i) {
        if (i >= u_curtains) break;
        float fi = float(i);
        float seed = fi * 17.17 + 3.1;

        // Horizontal sway of the ribbon base (loop-periodic).
        float x0 = 0.12 + fi * 0.17 + 0.05 * sin(ph + seed);

        // Organic distortion: two fbm sways, sampled along the loop circle.
        float sway = (fbm(vec2(uv.y * 2.2 + seed * 3.0, loop_xy.x * 1.3 + fi)) - 0.5) * 2.0;
        float bend = (fbm(vec2(uv.y * 1.1 - seed, loop_xy.y * 1.1 + fi * 2.0)) - 0.5) * 2.0;
        float cx = x0 + sway * 0.10 * (0.5 + u_distortion) + bend * 0.05 * u_distortion;

        // Ribbon width breathes on a 2nd harmonic.
        float width = 0.035 + 0.022 * (0.5 + 0.5 * sin(ph * 2.0 + seed * 5.0));
        float dx = (uv.x - cx) / width;
        float band = exp(-dx * dx);

        // Vertical envelope: bright core with a longer ray tail (asymmetric),
        // core position drifts vertically on the fundamental harmonic.
        float ycore = uv.y - (0.42 + 0.06 * sin(ph + seed * 2.0));
        float ray = exp(-pow(max(ycore, 0.0) * 2.4, 1.6)) * 0.85 +
                    exp(-pow(abs(ycore) * 5.0, 2.0)) * 0.5;

        // Fine vertical ray striations with a slow periodic shimmer. The fbm
        // samples the loop circle (never the raw phase) so the wrap is seam-free.
        float striation = 0.72 + 0.28 * sin(uv.x * 210.0 +
                                            fbm(vec2(uv.y * 3.0 + loop_xy.x * 1.7,
                                                     loop_xy.y * 1.7 + seed)) * 9.0 +
                                            seed * 4.0 + ph * 2.0);

        // Palette drift per curtain (loop-periodic).
        vec3 curt_col = mix(u_primary, u_secondary, 0.5 + 0.5 * sin(seed * 2.3 + ph));

        float amp = band * ray * striation;
        col += curt_col * amp * u_glow * (0.5 + 0.5 * fract(seed * 1.7));
    }

    // Soft bloom: Reinhard-style rolloff keeps additive overlaps glowing
    // without harsh clipping; slight lift for atmosphere.
    col = col / (1.0 + col * 0.35);
    col = pow(col, vec3(0.92));

    float vign = smoothstep(1.3, 0.4, length(uv - 0.5) * 1.5);
    col *= 0.7 + 0.3 * vign;

    finalColor = vec4(col, 1.0);
}