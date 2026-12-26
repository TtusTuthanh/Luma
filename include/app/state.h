#pragma once

#include "simulation/parameters.h"

// AppState: the single mutable state object owned by `app` (spec Key
// Entities). Raylib-free by design so tests and `config` consume these types
// without a window (Constitution V).

namespace luma::app {

// The four generative modes (FR-001). Order is the registry order (T017)
// and matches simulation::kModeParamRanges indexing.
enum class ModeId {
    particle_field = 0,
    fluid_waves = 1,
    aurora = 2,
    geometric_orbit = 3,
};

// Color entity (spec Key Entities). Single source of truth: the raylib/app-
// free simulation::ModeColor; aliased here so AppState code keeps its name.
using ColorSpec = simulation::ModeColor;

// T012: the old GlobalParameters duplicate of ModeParameters' speed/density
// is gone — AppState stores ONE parameter set (global controls + active-mode
// extras + palette). Extras are per active mode; on switch the app reloads
// the new mode's declared defaults (apply_extras_defaults).
struct AppState {
    ModeId active_mode = ModeId::particle_field;
    simulation::ModeParameters parameters;
};

}  // namespace luma::app