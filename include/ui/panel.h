#pragma once

#include <array>
#include <string>
#include <vector>

#include "app/state.h"
#include "raylib.h"
#include "simulation/parameters.h"
#include "ui/actions.h"
#include "ui/widgets.h"

namespace luma::ui {

// Preset UI state shared by the panel (name field + list) and the toolbar
// (Save/Load buttons). Owned by the Ui facade — no globals (Constitution II).
// `names` holds file names only; paths are composed by `app`/`config`.
struct PresetListState {
    std::vector<std::string> names;  // sorted *.json file names
    bool needs_rescan = true;        // panel rescans on demand (after saves)
    int selected = -1;               // index into `names` for Load
    std::string name_input;          // Save-as name (text field bound)
    TextFieldState field;
};

// Control panel (T021): mode-adaptive column docked right — global controls,
// the active mode's extras, the shared FR-007 color picker, and the preset
// name/list. Content is a single scrollable column inside a scissored frame:
// at any window size the three regions stay correct without clipping (T023).
// Mutates ONLY AppState parameters (Constitution II); app-owned operations go
// through Actions.
class Panel {
public:
    void frame(app::AppState& state, const Actions& actions, PresetListState& presets,
               Rectangle panel_rect, float dt, const Font& font);

private:
    std::array<SliderState, 2> global_sliders_{};  // speed, density
    std::array<SliderState, simulation::kModeExtraCount> extra_sliders_{};
    std::array<HueState, 3> hue_states_{};
    std::array<float, kSwatchCount> swatch_hover_{};
    std::vector<float> row_hover_;  // list rows; resized only when the list changes
    int active_color_ = 0;          // swatch target: 0 primary, 1 secondary, 2 background
    float scroll_ = 0.0f;
    float max_scroll_ = 0.0f;  // from the previous frame (1-frame lag, invisible)
};

}  // namespace luma::ui