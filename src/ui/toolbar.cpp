#include "ui/toolbar.h"

#include <algorithm>

#include "ui/mode_labels.h"
#include "ui/theme.h"

namespace luma::ui {
namespace {

using simulation::approach;  // shared dt easing (simulation/delta_time.h, T008)

constexpr int kTabHeight = 26;
constexpr int kButtonHeight = 26;
constexpr int kTabGap = 4;
constexpr int kButtonGap = 6;

// Action button labels: full set for comfortable widths, compact set below
// theme::kToolbarCompactBelow so the bar never clips (T023).
const char* const kActionLabelsFull[5] = {"Randomize", "Fullscreen", "Export", "Save",
                                          "Load"};
const char* const kActionLabelsCompact[5] = {"Random", "Full", "PNG", "Save", "Load"};

}  // namespace

void Toolbar::frame(app::AppState& state, const Actions& actions, MessageBoard& board,
                    PresetListState& presets, Rectangle toolbar_rect, float dt,
                    const Font& font) {
    // Chrome: flat backdrop + 1px border on the canvas-facing edge.
    DrawRectangleRec(toolbar_rect, theme::kBackdrop);
    DrawRectangle(static_cast<int>(toolbar_rect.x),
                  static_cast<int>(toolbar_rect.y + toolbar_rect.height) - 1,
                  static_cast<int>(toolbar_rect.width), 1, theme::kBorder);

    const Vector2 mouse = GetMousePosition();
    const bool pressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    const bool released = IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
    const int bar_cy = static_cast<int>(toolbar_rect.y + (toolbar_rect.height - kTabHeight) * 0.5f);

    // Wordmark: quiet identity, letterspaced, muted (FR-015).
    draw_text(font, "L U M A", static_cast<int>(toolbar_rect.x) + theme::kSpace4,
              bar_cy + (kTabHeight - theme::kFontSmall) / 2, theme::kFontSmall,
              theme::kTextDim);
    float cursor = toolbar_rect.x + theme::kSpace4 +
                   measure_text(font, "L U M A", theme::kFontSmall) + theme::kSpace4;

    // Mode tabs (FR-001 selector). Active tab: persistent tint, accent
    // underline, bright label. Click fires on release while hovered.
    const bool compact = toolbar_rect.width < theme::kToolbarCompactBelow;
    const auto& tab_labels = compact ? kModeTabLabelsCompact : kModeTabLabels;
    const int active_mode = static_cast<int>(state.active_mode);
    for (int i = 0; i < simulation::kModeCount; ++i) {
        const int tw =
            measure_text(font, tab_labels[i], theme::kFontBody) + theme::kControlPaddingH;
        const Rectangle tab{cursor, static_cast<float>(bar_cy), static_cast<float>(tw),
                            static_cast<float>(kTabHeight)};
        const bool hovered = CheckCollisionPointRec(mouse, tab);
        ButtonState& st = tab_states_[i];
        if (pressed && hovered) st.pressing = true;
        st.hover_t = approach(st.hover_t, (hovered || i == active_mode) ? 1.0f : 0.0f, dt);
        if (released) {
            if (st.pressing && hovered && i != active_mode) {
                actions.switch_mode(static_cast<app::ModeId>(i));
            }
            st.pressing = false;
        }

        if (st.hover_t > 0.02f) {  // active tabs hold hover_t at 1 (persistent tint)
            Color c = theme::kHoverTint;
            c.a = static_cast<unsigned char>(255.0f * 0.7f * st.hover_t);
            DrawRectangleRec(tab, c);
        }
        draw_text(font, tab_labels[i],
                  static_cast<int>(tab.x +
                                   (tab.width - measure_text(font, tab_labels[i], theme::kFontBody)) *
                                   0.5f),
                  bar_cy + (kTabHeight - theme::kFontBody) / 2, theme::kFontBody,
                  i == active_mode ? theme::kTextBright
                                   : ColorLerp(theme::kTextDim, theme::kText, st.hover_t));
        if (i == active_mode) {
            DrawRectangle(static_cast<int>(tab.x) + 6,
                          static_cast<int>(toolbar_rect.y + toolbar_rect.height) - 3,
                          tw - 12, 2, theme::kAccent);
        }
        cursor += tw + kTabGap;
    }

    // Action buttons, right-aligned. Widths first (stack array — no alloc).
    const char* const* labels = compact ? kActionLabelsCompact : kActionLabelsFull;
    int widths[5];
    int total = 0;
    for (int i = 0; i < 5; ++i) {
        widths[i] =
            measure_text(font, labels[i], theme::kFontButton) + theme::kControlPaddingH;
        total += widths[i] + (i > 0 ? kButtonGap : 0);
    }
    float ax = toolbar_rect.x + toolbar_rect.width - theme::kSpace4 - static_cast<float>(total);
    for (int i = 0; i < 5; ++i) {
        const Rectangle btn{ax,
                            static_cast<float>(bar_cy + (kTabHeight - kButtonHeight) / 2),
                            static_cast<float>(widths[i]),
                            static_cast<float>(kButtonHeight)};
        ax += widths[i] + kButtonGap;
        const bool clicked =
            button(btn, action_states_[i], labels[i], dt, theme::kFontButton, font);
        if (!clicked) continue;
        switch (i) {
            case 0:
                actions.randomize();
                break;
            case 1:
                actions.toggle_fullscreen();
                break;
            case 2:
                actions.export_png();
                break;
            case 3:
                actions.save_preset(presets.name_input);
                break;
            case 4:
                if (presets.selected >= 0 &&
                    presets.selected < static_cast<int>(presets.names.size())) {
                    actions.load_preset(presets.names[presets.selected]);
                } else {
                    board.push_error("Select a preset to load.");
                }
                break;
        }
    }
}

}  // namespace luma::ui