#pragma once

#include <array>

#include "simulation/parameters.h"  // kModeCount

// UI-owned display labels. Machine names (particle_field, ...) stay in the
// simulation modes; the UI presents human labels. Index order matches
// app::ModeId / simulation::kModeParamRanges.

namespace luma::ui {

inline constexpr std::array<const char*, simulation::kModeCount> kModeDisplayNames{
    {"Particle Field", "Fluid Waves", "Aurora", "Geometric Orbit"}};

// Toolbar tab labels: full set, plus a compact set for narrow windows
// (T023: no clipping at 640 px — labels shrink instead of overflowing).
inline constexpr std::array<const char*, simulation::kModeCount> kModeTabLabels{
    {"Particles", "Waves", "Aurora", "Orbit"}};
inline constexpr std::array<const char*, simulation::kModeCount> kModeTabLabelsCompact{
    {"Part", "Wave", "Aurora", "Orb"}};

}  // namespace luma::ui