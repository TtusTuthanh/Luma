#pragma once

#include <array>

#include "app/state.h"
#include "raylib.h"
#include "simulation/parameters.h"
#include "ui/actions.h"
#include "ui/messages.h"
#include "ui/panel.h"  // PresetListState (Save reads the name, Load the selection)
#include "ui/widgets.h"

namespace luma::ui {

// Toolbar (T020): small bar across the top — mode selector tabs on the left,
// global action buttons on the right (Randomize, Fullscreen, Export, Save
// preset, Load preset). Visually subordinate to the canvas (FR-014): 44 px,
// flat chrome, muted type. Every button is wired to real behavior before the
// task is done (Constitution IV — no dead buttons, no stub states). Labels
// switch to a compact set on narrow windows so nothing ever clips (T023).
class Toolbar {
public:
    void frame(app::AppState& state, const Actions& actions, MessageBoard& board,
               PresetListState& presets, Rectangle toolbar_rect, float dt,
               const Font& font);

private:
    std::array<ButtonState, simulation::kModeCount> tab_states_{};
    // Action order: Randomize, Fullscreen, Export, Save, Load.
    std::array<ButtonState, 5> action_states_{};
};

}  // namespace luma::ui