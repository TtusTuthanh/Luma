#pragma once

#include "app/state.h"
#include "raylib.h"
#include "ui/actions.h"
#include "ui/layout.h"
#include "ui/messages.h"
#include "ui/panel.h"
#include "ui/toolbar.h"

// UI module facade. The scaffold's frozen entry (`void draw(AppState&)`) is
// replaced now that real controls exist (Constitution IV: no placeholder UI —
// and the old entry explicitly said "Not called by App until a real control
// exists"). App owns exactly one Ui instance; all UI state lives there (no
// globals, Constitution II). frame() runs AFTER the scene is presented: it
// processes input, mutates only AppState parameters, invokes app-owned
// Actions (mode switch, fullscreen, export, presets), and draws the overlay.
// The canvas itself receives no UI input (T025): widgets only react inside
// their own rects, and the artwork is autonomous anyway.

namespace luma::ui {

class Ui {
public:
    void frame(app::AppState& state, const Actions& actions, const Layout& layout,
               float dt);

    // App pushes FR-013 messages (export/preset results) through the board.
    MessageBoard& messages() { return board_; }
    // App flags preset-list rescans after successful saves.
    PresetListState& presets() { return presets_; }
    // The bundled UI font (T002/T024). App loads it once at startup and hands
    // it over; every text site renders in it (raylib has no global setter).
    void set_font(Font font) { font_ = font; }

private:
    Toolbar toolbar_;
    Panel panel_;
    MessageBoard board_;
    PresetListState presets_;
    Font font_{};  // invalid until set_font; DrawTextEx falls back safely
};

}  // namespace luma::ui