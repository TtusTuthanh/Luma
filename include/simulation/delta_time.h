#pragma once

#include <algorithm>
#include <cmath>

// Shared delta-time utilities (T008, NFR-001): the single ceiling on how much
// simulation time one frame may advance, plus the frame-rate-independent
// easing used by every UI transition. Raylib-free by design — the app, the
// UI, and the test suite share this one source.

namespace luma::simulation {

// A stalled tab must not advance the simulation by a huge step. 1/20 s =
// 50 ms ceiling. App::run clamps dt HERE at the loop boundary, so every mode
// receives already-clamped dt (per-mode physics integrates that dt directly;
// a one-size velocity integrator would be a fake abstraction over four
// genuinely different motion laws).
inline constexpr double kMaxFrameDeltaTime = 1.0 / 20.0;

inline double clamp_dt(double dt) noexcept {
    return std::clamp(dt, 0.0, kMaxFrameDeltaTime);
}

// Exact exponential approach toward `target` — frame-rate independent
// (NFR-001): the fraction covered per step is 1 - e^(-rate*dt), so the same
// wall time produces the same state at 30/60/144 fps. Used by every hover /
// press / scroll transition in the UI.
inline float approach(float current, float target, float dt,
                      float rate = 14.0f) noexcept {
    return current + (target - current) * (1.0f - std::exp(-rate * dt));
}

}  // namespace luma::simulation