#pragma once

#include <algorithm>
#include <array>
#include <cmath>

// Single source of truth for mode parameters (T012): numeric ranges,
// per-mode extras, defaults, and the palette triples modes consume.
// Raylib/app-free so `app`, `ui`, `config`, and tests share it without a
// window (Constitution II: these types flow app -> simulation, never back).

namespace luma::simulation {

inline constexpr int kModeExtraCount = 3;  // mode-specific slots per mode
inline constexpr int kModeCount = 4;       // matches app::ModeId order (FR-001)

// Linear RGB triple in [0,1]. `app` aliases it as ColorSpec (spec Key
// Entities); `config` mirrors it as RgbColor for JSON. Simulation stays
// free of both layers.
struct ModeColor {
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
};

// Numeric parameters a mode consumes: the global controls (FR-007) plus
// per-mode extras. `app` maps AppState -> ModeParameters (T017); modes clamp
// defensively via clamp_parameters().
struct ModeParameters {
    double speed = 1.0;
    double density = 0.5;
    std::array<double, kModeExtraCount> extras{{0.0, 0.0, 0.0}};
    ModeColor primary{0.35f, 0.72f, 1.00f};      // T012 defaults (FR-007)
    ModeColor secondary{0.85f, 0.35f, 0.95f};
    ModeColor background{0.04f, 0.045f, 0.06f};  // deep charcoal (FR-015)
};

// Declared valid range + default for one parameter (T012 acceptance: every
// parameter has a min/max used by UI clamping and preset validation).
struct ParamRange {
    const char* name;
    double min;
    double max;
    double def;
};

// Global controls (FR-007).
inline constexpr std::array<ParamRange, 2> kGlobalParamRanges{{
    {"speed", 0.10, 3.00, 1.00},
    {"density", 0.05, 1.00, 0.50},
}};

// Per-mode extras, indexed [mode][slot]; mode order matches app::ModeId:
// 0 particle_field, 1 fluid_waves, 2 aurora, 3 geometric_orbit.
inline constexpr std::array<std::array<ParamRange, kModeExtraCount>, kModeCount>
    kModeParamRanges{{{{
        // particle_field: cohesion, trail persistence, turbulence.
        {"attraction", 0.0, 2.0, 1.0},
        {"trail", 0.80, 0.995, 0.94},
        {"turbulence", 0.0, 2.0, 1.0},
    }}, {{
        // fluid_waves: band intensity, layer count, distortion.
        {"intensity", 0.0, 2.0, 1.0},
        {"layers", 2.0, 8.0, 5.0},
        {"distortion", 0.0, 2.0, 1.0},
    }}, {{
        // aurora: curtain count, glow strength, distortion.
        {"curtains", 2.0, 8.0, 5.0},
        {"glow", 0.0, 2.0, 1.0},
        {"distortion", 0.0, 2.0, 1.0},
    }}, {{
        // geometric_orbit: radius scale, ring count, speed variation.
        {"orbit_radius", 0.20, 1.00, 0.70},
        {"ring_count", 2.0, 12.0, 6.0},
        {"speed_variation", 0.0, 1.0, 0.5},
    }}}};

inline double clamp_param(double value, const ParamRange& range) {
    return std::clamp(value, range.min, range.max);
}

// Returns a copy clamped into every declared range for `mode_index`
// (order of kModeParamRanges). Modes call this in set_parameters().
inline ModeParameters clamp_parameters(ModeParameters params, int mode_index) {
    params.speed = clamp_param(params.speed, kGlobalParamRanges[0]);
    params.density = clamp_param(params.density, kGlobalParamRanges[1]);
    for (int i = 0; i < kModeExtraCount; ++i) {
        params.extras[i] = clamp_param(params.extras[i], kModeParamRanges[mode_index][i]);
    }
    return params;
}

// Fills extras with the mode's declared defaults (used on mode switch: the
// new mode "starts with its own parameters", spec US1 scenario 2).
inline void apply_extras_defaults(ModeParameters& params, int mode_index) noexcept {
    for (int i = 0; i < kModeExtraCount; ++i) {
        params.extras[i] = kModeParamRanges[mode_index][i].def;
    }
}

// Exact field equality. Used by the app's parameter dirty-check (push UI /
// randomize / preset changes into the active mode only when something moved)
// and by preset round-trip verification (SC-003). Floats round-trip exactly
// through JSON (shortest-representation serialization), so == is intentional.
inline bool operator==(const ModeColor& a, const ModeColor& b) noexcept {
    return a.r == b.r && a.g == b.g && a.b == b.b;
}

inline bool operator==(const ModeParameters& a, const ModeParameters& b) noexcept {
    return a.speed == b.speed && a.density == b.density && a.extras == b.extras &&
           a.primary == b.primary && a.secondary == b.secondary &&
           a.background == b.background;
}

// HSV <-> RGB for the palette tools: the FR-007 hue-slider picker (`ui`) and
// the coherent-palette randomizer (`config`). Channels and hue in [0,1]; hue
// wraps. Pure data math in the raylib-free single-source header so `ui` and
// `config` share ONE implementation (Constitution V: testable without a window).
inline ModeColor hsv_to_rgb(double h, double s, double v) noexcept {
    h = h - std::floor(h);  // wrap into [0,1)
    if (s <= 0.0) return ModeColor{static_cast<float>(v), static_cast<float>(v),
                                   static_cast<float>(v)};
    const double sector = h * 6.0;
    const int i = static_cast<int>(sector) % 6;
    const double f = sector - std::floor(sector);
    const double p = v * (1.0 - s);
    const double q = v * (1.0 - s * f);
    const double t = v * (1.0 - s * (1.0 - f));
    switch (i) {
        case 0:  return ModeColor{static_cast<float>(v), static_cast<float>(t), static_cast<float>(p)};
        case 1:  return ModeColor{static_cast<float>(q), static_cast<float>(v), static_cast<float>(p)};
        case 2:  return ModeColor{static_cast<float>(p), static_cast<float>(v), static_cast<float>(t)};
        case 3:  return ModeColor{static_cast<float>(p), static_cast<float>(q), static_cast<float>(v)};
        case 4:  return ModeColor{static_cast<float>(t), static_cast<float>(p), static_cast<float>(v)};
        default: return ModeColor{static_cast<float>(v), static_cast<float>(p), static_cast<float>(q)};
    }
}

inline void rgb_to_hsv(const ModeColor& c, double& h, double& s, double& v) noexcept {
    const double r = c.r, g = c.g, b = c.b;
    const double max_v = std::max({r, g, b});
    const double min_v = std::min({r, g, b});
    const double delta = max_v - min_v;
    v = max_v;
    s = max_v <= 0.0 ? 0.0 : delta / max_v;
    if (delta <= 0.0) {
        h = 0.0;
        return;
    }
    if (max_v == r) {
        h = std::fmod((g - b) / delta, 6.0);
    } else if (max_v == g) {
        h = (b - r) / delta + 2.0;
    } else {
        h = (r - g) / delta + 4.0;
    }
    h /= 6.0;
    if (h < 0.0) h += 1.0;
}

}  // namespace luma::simulation