#pragma once

#include <functional>
#include <string>

#include "app/state.h"  // ModeId (pure types; ui -> app/state.h is sanctioned)

// Callbacks the UI invokes for app-owned operations (mode lifecycle,
// fullscreen, export, presets). The UI mutates only AppState parameters
// directly (Constitution II); anything that touches the window, renderer, or
// filesystem goes through these. App fills them ONCE in run() — the lambdas
// capture a single pointer, so no per-frame allocation (NFR-003).

namespace luma::ui {

struct Actions {
    std::function<void(app::ModeId)> switch_mode;
    std::function<void()> randomize;
    std::function<void()> toggle_fullscreen;
    std::function<void()> export_png;
    std::function<void(const std::string& raw_name)> save_preset;
    std::function<void(const std::string& file_name)> load_preset;
};

}  // namespace luma::ui