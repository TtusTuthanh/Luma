#pragma once

#include "raylib.h"

// Explicit-font text helpers (T002/T024: the bundled font is the ONLY font —
// raylib has no global font setter, so every text site passes its Font).
// Spacing mirrors raylib's own DrawText/MeasureText (fontSize/10), keeping
// layout metrics identical to the default-font code these replace.

namespace luma::ui {

inline void draw_text(Font font, const char* text, int x, int y, int font_size,
                      Color color) {
    DrawTextEx(font, text, Vector2{static_cast<float>(x), static_cast<float>(y)},
               static_cast<float>(font_size), static_cast<float>(font_size / 10),
               color);
}

inline int measure_text(Font font, const char* text, int font_size) {
    return static_cast<int>(
        MeasureTextEx(font, text, static_cast<float>(font_size),
                      static_cast<float>(font_size / 10))
            .x);
}

}  // namespace luma::ui