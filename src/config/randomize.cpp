#include "config/randomize.h"

#include <algorithm>
#include <cmath>

namespace luma::config {
namespace {

using simulation::ModeColor;
using simulation::ModeParameters;
using simulation::kModeCount;
using simulation::kModeExtraCount;
using simulation::kModeParamRanges;

// Tasteful sub-bands inside the declared ranges (FR-008c: interesting, never
// chaotic). Every value below still satisfies the declared [min,max].
constexpr double kSpeedLo = 0.45;
constexpr double kSpeedHi = 2.20;
constexpr double kDensityLo = 0.25;
constexpr double kDensityHi = 0.85;
// Fast/slow correlation guard: below this speed the density is capped.
constexpr double kSlowSpeed = 0.75;
constexpr double kSlowDensityCap = 0.65;
// Particle trails: long but never infinite (declared range is [0.80,0.995]).
constexpr double kTrailLo = 0.88;
constexpr double kTrailHi = 0.99;
// Palette: secondary hue shift candidates (analogous x2, complementary-ish).
constexpr double kShiftAnalogPos = 0.09;
constexpr double kShiftAnalogNeg = -0.11;
constexpr double kShiftComplement = 0.47;

double lerp(double a, double b, double t) { return a + (b - a) * t; }

double pick(std::uniform_real_distribution<double>& d, std::mt19937& rng) {
    return d(rng);
}

ModeColor vivid(double hue, double s_lo, double s_hi, double v_lo, double v_hi,
                std::uniform_real_distribution<double>& d, std::mt19937& rng) {
    return simulation::hsv_to_rgb(hue, lerp(s_lo, s_hi, pick(d, rng)),
                                  lerp(v_lo, v_hi, pick(d, rng)));
}

}  // namespace

void randomize_parameters(ModeParameters& params, int mode_index, std::mt19937& rng) {
    mode_index = std::clamp(mode_index, 0, kModeCount - 1);
    std::uniform_real_distribution<double> d(0.0, 1.0);

    // 1) Correlated speed/density via one "energy" draw (FR-008c).
    const double energy = pick(d, rng);
    double speed = lerp(0.55, 2.10, energy) + (pick(d, rng) - 0.5) * 0.30;
    double density = lerp(0.80, 0.30, energy) + (pick(d, rng) - 0.5) * 0.15;
    if (speed < kSlowSpeed) density = std::min(density, kSlowDensityCap);
    speed = std::clamp(speed, kSpeedLo, kSpeedHi);
    density = std::clamp(density, kDensityLo, kDensityHi);

    // 2) Extras: middle 70% of each declared range (no degenerate extremes).
    //    Count-like parameters (layers/curtains/ring_count) are rounded by
    //    the modes themselves, so continuous draws are safe here.
    for (int i = 0; i < kModeExtraCount; ++i) {
        const simulation::ParamRange& r = kModeParamRanges[mode_index][i];
        const double span = r.max - r.min;
        double v = r.min + span * (0.15 + 0.70 * pick(d, rng));
        if (mode_index == 0 && i == 1) v = std::clamp(v, kTrailLo, kTrailHi);
        params.extras[i] = std::clamp(v, r.min, r.max);
    }

    // 3) Harmonious palette: one base hue, one shift rule, dark tinted sky.
    const double base_hue = pick(d, rng);
    const double shift_pick = pick(d, rng);
    const double shift = shift_pick < 0.40 ? kShiftAnalogPos
                        : shift_pick < 0.70 ? kShiftAnalogNeg
                                            : kShiftComplement;
    params.primary = vivid(base_hue, 0.62, 0.92, 0.82, 1.00, d, rng);
    params.secondary = vivid(base_hue + shift, 0.60, 0.95, 0.80, 1.00, d, rng);
    params.background =
        vivid(base_hue + (pick(d, rng) - 0.5) * 0.06, 0.12, 0.37, 0.035, 0.11, d, rng);

    params.speed = speed;
    params.density = density;
}

}  // namespace luma::config