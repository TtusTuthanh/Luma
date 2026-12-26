#pragma once

#include <memory>

#include "app/state.h"
#include "simulation/mode.h"

namespace luma::app {

// Mode registry (T017): the only place that knows every concrete mode.
// Returns a fresh, uninitialized instance; returns nullptr for an unknown id
// (the caller keeps the current mode and logs).
std::unique_ptr<simulation::Mode> create_mode(ModeId id);

}  // namespace luma::app