#include "ui/panel.h"

#include <algorithm>
#include <cstdio>

#include "config/preset_io.h"  // ui -> config is sanctioned (plan.md Structure)
#include "simulation/parameters.h"
#include "ui/mode_labels.h"
#include "ui/theme.h"

namespace luma::ui {
namespace {

using simulation::approach;  // shared dt easing (simulation/delta_time.h, T008)
using simulation::kModeExtraCount;
using simulation::kModeParamRanges;

// Letterspaced uppercase section label ("GLOBAL" -> "G L O B A L"); stack
// buffer only, no allocation (NFR-003). Returns the new y cursor.
float section_label(Font font, float x, float y, const char* text) {
    char spaced[96];
    size_t out = 0;
    bool prev_space = true;
    for (const char* p = text; *p != '\0' && out < sizeof(spaced) - 2; ++p) {
        char c = *p;
        if (c == ' ') {
            if (!prev_space) {
                spaced[out++] = ' ';
                spaced[out++] = ' ';
                prev_space = true;
            }
            continue;
        }
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
        if (!prev_space) spaced[out++] = ' ';
        spaced[out++] = c;
        prev_space = false;
    }
    spaced[out] = '\0';
    draw_text(font, spaced, static_cast<int>(x), static_cast<int>(y), theme::kFontTiny,
              theme::kTextDim);
    return y + theme::kFontTiny + theme::kSpace3;
}

// "orbit_radius" -> "ORBIT RADIUS" (stack buffer).
void pretty_param_name(char* out, size_t cap, const char* name) {
    size_t o = 0;
    for (; *name != '\0' && o + 1 < cap; ++name) {
        char c = *name;
        if (c == '_' || c == '-') c = ' ';
        else if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
        out[o++] = c;
    }
    out[o] = '\0';
}

}  // namespace

void Panel::frame(app::AppState& state, const Actions& actions, PresetListState& presets,
                  Rectangle panel_rect, float dt, const Font& font) {
    // Chrome: flat backdrop + 1px border on the canvas-facing edge.
    DrawRectangleRec(panel_rect, theme::kBackdrop);
    DrawRectangle(static_cast<int>(panel_rect.x), static_cast<int>(panel_rect.y), 1,
                  static_cast<int>(panel_rect.height), theme::kBorder);

    // Wheel over the panel scrolls the content column when it overflows
    // (T023: no clipping at any size; single scroll model for the whole panel).
    const float wheel = GetMouseWheelMove();
    if (CheckCollisionPointRec(GetMousePosition(), panel_rect) && wheel != 0.0f &&
        max_scroll_ > 0.0f) {
        scroll_ = std::clamp(scroll_ - wheel * 36.0f, 0.0f, max_scroll_);
    }

    BeginScissorMode(static_cast<int>(panel_rect.x), static_cast<int>(panel_rect.y),
                     static_cast<int>(panel_rect.width), static_cast<int>(panel_rect.height));

    const int mode_index = static_cast<int>(state.active_mode);
    const float x = panel_rect.x + theme::kSpace4;
    const float w = panel_rect.width - theme::kSpace4 * 2.0f;
    float y = panel_rect.y + theme::kSpace4 - scroll_;

    // ---- GLOBAL (FR-007) --------------------------------------------------
    y = section_label(font, x, y, "Global");
    Rectangle row{x, y, w, static_cast<float>(theme::kSliderRowHeight)};
    slider(row, global_sliders_[0], simulation::kGlobalParamRanges[0], "Speed",
           state.parameters.speed, dt, font);
    y += theme::kSliderRowHeight;
    row = Rectangle{x, y, w, static_cast<float>(theme::kSliderRowHeight)};
    slider(row, global_sliders_[1], simulation::kGlobalParamRanges[1], "Density",
           state.parameters.density, dt, font);
    y += theme::kSliderRowHeight + theme::kSpace3;

    // ---- ACTIVE MODE extras (FR-006: panel adapts to the mode) ------------
    y = section_label(font, x, y, kModeDisplayNames[mode_index]);
    for (int i = 0; i < kModeExtraCount; ++i) {
        const simulation::ParamRange& range = kModeParamRanges[mode_index][i];
        char label[32];
        pretty_param_name(label, sizeof(label), range.name);
        const Rectangle extra_row{x, y, w, static_cast<float>(theme::kSliderRowHeight)};
        slider(extra_row, extra_sliders_[i], range, label, state.parameters.extras[i],
               dt, font);
        y += theme::kSliderRowHeight;
    }
    y += theme::kSpace3;

    // ---- COLOR (FR-007: one shared picker design, three controls) ---------
    y = section_label(font, x, y, "Color");
    static const char* const kColorNames[3] = {"Primary", "Secondary", "Background"};
    simulation::ModeColor* const colors[3] = {&state.parameters.primary,
                                              &state.parameters.secondary,
                                              &state.parameters.background};
    const Vector2 mouse = GetMousePosition();
    for (int i = 0; i < 3; ++i) {
        const float row_h = static_cast<float>(theme::kColorRowHeight);
        // Chip (click activates the row as the swatch target).
        const Rectangle chip{x, y + (row_h - 18.0f) * 0.5f, 18.0f, 18.0f};
        DrawRectangleRec(chip, color_of(*colors[i]));
        DrawRectangleLinesEx(Rectangle{chip.x - 0.5f, chip.y - 0.5f, chip.width + 1.0f,
                                       chip.height + 1.0f},
                             1.0f, i == active_color_ ? theme::kAccent : theme::kBorder);
        // Label.
        const Rectangle label_hit{x + 26.0f, y, 74.0f, row_h};
        draw_text(font, kColorNames[i], static_cast<int>(label_hit.x),
                  static_cast<int>(y + (row_h - theme::kFontBody) * 0.5f),
                  theme::kFontBody,
                  i == active_color_ ? theme::kTextBright : theme::kTextDim);
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
            CheckCollisionPointRec(mouse, label_hit)) {
            active_color_ = i;
        }
        // Hue strip (shared widget; drag preserves S/V).
        const Rectangle hue{x + 104.0f, y + (row_h - 8.0f) * 0.5f, w - 104.0f, 8.0f};
        hue_strip(hue, hue_states_[i], *colors[i], dt);
        y += row_h;
    }
    // Shared swatch strip: click applies to the active color row.
    const Rectangle sw{x, y + theme::kSpace2, w, 18.0f};
    const int picked = swatch_strip(sw, swatch_hover_, dt);
    if (picked >= 0) *colors[active_color_] = swatch_colors()[picked];
    y += 18.0f + theme::kSpace3;

    // ---- PRESET (FR-011/FR-012; Save/Load buttons live in the toolbar) ----
    y = section_label(font, x, y, "Preset");
    const Rectangle field{x, y, w, static_cast<float>(theme::kFieldHeight)};
    text_field(field, presets.field, presets.name_input, dt, 32, "Preset name", font);
    // Enter in the field saves (the app validates + toasts the result).
    if (presets.field.focused &&
        (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER))) {
        actions.save_preset(presets.name_input);
    }
    y += theme::kFieldHeight + theme::kSpace2;

    if (presets.needs_rescan) {
        presets.names = config::list_presets(config::presets_directory());
        presets.needs_rescan = false;
        if (presets.selected >= static_cast<int>(presets.names.size())) {
            presets.selected = -1;
        }
    }
    if (row_hover_.size() != presets.names.size()) {
        row_hover_.resize(presets.names.size(), 0.0f);
    }
    if (presets.names.empty()) {
        draw_text(font, "No presets yet", static_cast<int>(x), static_cast<int>(y),
                  theme::kFontSmall, ColorLerp(theme::kTextDim, theme::kBackdrop, 0.4f));
        y += theme::kListRowHeight;
    } else {
        for (size_t i = 0; i < presets.names.size(); ++i) {
            const Rectangle row_r{x, y, w, static_cast<float>(theme::kListRowHeight)};
            const bool hovered = CheckCollisionPointRec(mouse, row_r);
            row_hover_[i] = approach(row_hover_[i], hovered ? 1.0f : 0.0f, dt);
            const bool selected = static_cast<int>(i) == presets.selected;
            if (selected) {
                DrawRectangleRec(row_r, theme::kHoverTint);
                DrawRectangle(static_cast<int>(row_r.x), static_cast<int>(row_r.y), 2,
                              static_cast<int>(row_r.height), theme::kAccent);
            } else if (row_hover_[i] > 0.02f) {
                Color c = theme::kHoverTint;
                c.a = static_cast<unsigned char>(255.0f * 0.35f * row_hover_[i]);
                DrawRectangleRec(row_r, c);
            }
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hovered) {
                presets.selected = static_cast<int>(i);  // select; Load is a toolbar action
            }
            draw_text(font, presets.names[i].c_str(),
                      static_cast<int>(row_r.x + (selected ? 10.0f : 8.0f)),
                      static_cast<int>(row_r.y + (row_r.height - theme::kFontSmall) * 0.5f),
                      theme::kFontSmall, selected ? theme::kTextBright : theme::kTextDim);
            y += theme::kListRowHeight;
        }
    }

    // Content extent -> scroll range for the next frame (1-frame lag).
    const float content_bottom = y + theme::kSpace4;
    const float visible_bottom = panel_rect.y + panel_rect.height - theme::kSpace4;
    max_scroll_ = std::max(0.0f, content_bottom - visible_bottom);
    scroll_ = std::clamp(scroll_, 0.0f, max_scroll_);

    EndScissorMode();
}

}  // namespace luma::ui
