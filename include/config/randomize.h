#pragma once

#include <random>

#include "simulation/parameters.h"

// Coherent random parameter generation (T030, FR-008). `config` stays
// raylib-free; the caller (`app`) owns the engine and applies the result.
// Rules (FR-008c, spec SC-002 — "visually interesting, not chaotic"):
//   - speed/density are correlated through an "energy" draw: fast pieces get
//     moderate density, slow pieces may be dense; near-zero speed with high
//     density (the spec's frozen-smear example) is impossible by construction;
//   - every value stays inside its declared range, biased toward the middle
//     70% so degenerate extremes never appear;
//   - palettes are harmonious shifts of one base hue; the background stays
//     dark and lightly tinted (artwork carries the neon, FR-015);
//   - the active mode is preserved structurally: the function receives a mode
//     index for range lookups only and never changes one.

namespace luma::config {

using simulation::ModeParameters;

// Randomizes `params` (speed, density, extras, palette) in place for the mode
// at `mode_index` (clamped defensively into [0, kModeCount)). `rng` is owned
// by the caller so runs are reproducible under a fixed seed (tests).
void randomize_parameters(ModeParameters& params, int mode_index, std::mt19937& rng);

}  // namespace luma::config