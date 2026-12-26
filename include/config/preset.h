#pragma once

#include <array>

#include "simulation/parameters.h"  // raylib-free data header: kModeExtraCount +
                                    // the declared ranges T029 validation consumes

// Preset schema (T029 owns the implementation). `config` never depends on
// `app` (Constitution II), so the schema mirrors AppState with plain types:
// mode as an index into app::ModeId, colors as RGB floats in [0,1]. The
// simulation data header is fair game: T012 mandates that every parameter's
// declared range is "used by UI clamping and preset validation" — one source
// of truth, no mirrored ranges to drift.

namespace luma::config {

inline constexpr int preset_schema_version = 1;

// Mode ids are indices into app::ModeId (FR-001: exactly four modes).
// `app` maps id -> mode; config validates the range only (split owned by T029).
inline constexpr int preset_mode_id_min = 0;
inline constexpr int preset_mode_id_max = 3;

struct RgbColor {
    std::array<float, 3> rgb{0.0f, 0.0f, 0.0f};
};

// Full persisted state (FR-011): mode + every parameter (global controls AND
// the active mode's extras — U4 deferred extras to T029; they land here) +
// every color, under a version field. Extras are validated against the
// ranges of the preset's own mode.
struct Preset {
    int schema_version = preset_schema_version;
    int mode_id = 0;
    double speed = 1.0;
    double density = 0.5;
    std::array<double, simulation::kModeExtraCount> extras{{0.0, 0.0, 0.0}};
    RgbColor primary;
    RgbColor secondary;
    RgbColor background;
};

}  // namespace luma::config