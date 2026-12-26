#pragma once

#include <array>
#include <string>

#include "raylib.h"
#include "simulation/delta_time.h"
#include "simulation/parameters.h"
#include "ui/text.h"

// Widget primitives (T019): slider, button, the shared FR-007 color picker
// parts (HSV hue strip + palette swatches), and a minimal text field. Every
// widget has hover + active feedback with dt-driven transitions (FR-016,
// NFR-001). Widget state lives in caller-owned structs — no globals, no
// per-frame allocation (NFR-003). Text renders in the caller-provided bundled
// Font (T024) via ui/text.h helpers.

namespace luma::ui {

// ModeColor (linear floats in [0,1]) -> raylib Color, clamped + rounded.
Color color_of(const simulation::ModeColor& c);

// ---- Slider ---------------------------------------------------------------

struct SliderState {
    bool dragging = false;
    float hover_t = 0.0f;  // 0 idle -> 1 hovered/dragging (animated)
};

// Horizontal slider bound to `value`, clamped to `range`. Label left, numeric
// value right (integral ranges print without decimals). Pressing inside the
// row starts a drag that survives leaving the row; release ends it. The row
// rect is the hit area (easier to grab than the thin track). Returns true
// when the value changed this frame.
bool slider(Rectangle rect, SliderState& st, const simulation::ParamRange& range,
            const char* label, double& value, float dt, const Font& font);

// ---- Button ---------------------------------------------------------------

struct ButtonState {
    bool pressing = false;
    float hover_t = 0.0f;
    float press_t = 0.0f;  // spikes on press, decays (active feedback)
};

// Compact text button. Fires on release while still hovered (press started
// inside). Returns true on click.
bool button(Rectangle rect, ButtonState& st, const char* label, float dt,
            int font_size, const Font& font);

// ---- Color picker (FR-007) ------------------------------------------------
// ONE shared picker design — HSV hue strip + palette swatches — rendered with
// raylib primitives and instantiated per color control. HSV math lives in
// simulation/parameters.h (raylib-free, shared with the randomizer).

struct HueState {
    bool dragging = false;
    float hover_t = 0.0f;  // marker brightness feedback (FR-016)
};

// Rainbow hue strip (segmented primitives; no gradient shader needed). Drag
// sets the color's hue while PRESERVING saturation/value; the marker shows
// the current hue. Returns true when the color changed.
bool hue_strip(Rectangle rect, HueState& st, simulation::ModeColor& color, float dt);

inline constexpr int kSwatchCount = 12;

// Curated swatch palette: 8 vivid hues + 4 dark/warm neutrals (stable order).
const std::array<simulation::ModeColor, kSwatchCount>& swatch_colors();

// Shared swatch strip; clicking applies a swatch to the active color row.
// `hover_t` is per-swatch animation state (caller-owned). Returns the index
// clicked, or -1.
int swatch_strip(Rectangle rect, std::array<float, kSwatchCount>& hover_t, float dt);

// ---- Text field -----------------------------------------------------------

struct TextFieldState {
    bool focused = false;
    float caret_t = 0.0f;  // dt-accumulated caret blink phase (wall-clock-free)
};

// Minimal single-line text field (preset names; no file dialogs per F-04).
// Click focuses; typing consumes GetCharPressed (printable ASCII only);
// BACKSPACE deletes; `text` is capped at max_len. A click anywhere outside
// the field blurs it. Returns true when the text changed. `placeholder` (dim
// hint drawn when empty) may be nullptr.
bool text_field(Rectangle rect, TextFieldState& st, std::string& text, float dt,
                int max_len = 32, const char* placeholder = nullptr,
                const Font& font = Font{});

}  // namespace luma::ui