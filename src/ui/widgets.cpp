#include "ui/widgets.h"

#include <cmath>
#include <cstdio>

#include "ui/theme.h"

namespace luma::ui {
namespace {

using simulation::approach;  // shared dt easing (simulation/delta_time.h, T008)
using simulation::ModeColor;

// "5" vs "5.00": integral ranges (layer/curtain/ring counts) print clean.
bool range_is_integral(const simulation::ParamRange& r) {
    return std::floor(r.min) == r.min && std::floor(r.max) == r.max;
}

}  // namespace

Color color_of(const ModeColor& c) {
    const auto channel = [](float v) {
        return static_cast<unsigned char>(std::clamp(v, 0.0f, 1.0f) * 255.0f + 0.5f);
    };
    return Color{channel(c.r), channel(c.g), channel(c.b), 255};
}

bool slider(Rectangle rect, SliderState& st, const simulation::ParamRange& range,
            const char* label, double& value, float dt, const Font& font) {
    const Vector2 mouse = GetMousePosition();
    const bool hovered = CheckCollisionPointRec(mouse, rect);
    const bool pressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    const bool released = IsMouseButtonReleased(MOUSE_BUTTON_LEFT);

    if (pressed && hovered) st.dragging = true;
    if (released) st.dragging = false;
    st.hover_t = approach(st.hover_t, (hovered || st.dragging) ? 1.0f : 0.0f, dt);

    const float track_x = rect.x + theme::kSpace2;
    const float track_w = rect.width - theme::kSpace2 * 2.0f;
    const double old = value;
    if (st.dragging && track_w > 1.0f) {
        const float t = std::clamp((mouse.x - track_x) / track_w, 0.0f, 1.0f);
        value = range.min + static_cast<double>(t) * (range.max - range.min);
    }
    value = simulation::clamp_param(value, range);

    // Label + value row.
    const Color label_color = ColorLerp(theme::kTextDim, theme::kText, st.hover_t);
    draw_text(font, label, static_cast<int>(rect.x), static_cast<int>(rect.y) + 1,
              theme::kFontBody, label_color);
    char buf[32];
    std::snprintf(buf, sizeof(buf), range_is_integral(range) ? "%.0f" : "%.2f", value);
    draw_text(font, buf,
              static_cast<int>(rect.x + rect.width) - measure_text(font, buf, theme::kFontSmall),
              static_cast<int>(rect.y) + 2, theme::kFontSmall, theme::kTextDim);

    // Track + fill + knob.
    const float track_y = rect.y + rect.height - 9.0f;
    DrawRectangleRec(Rectangle{track_x, track_y, track_w, 4.0f}, theme::kTrack);
    const float t = static_cast<float>((value - range.min) / (range.max - range.min));
    const Color fill = ColorLerp(theme::kFill, theme::kAccent, st.hover_t);
    DrawRectangleRec(Rectangle{track_x, track_y, track_w * t, 4.0f}, fill);
    const float knob_x = track_x + track_w * t;
    DrawRectangleRounded(Rectangle{knob_x - 5.0f, track_y - 5.0f, 10.0f, 14.0f}, 0.25f,
                         4, fill);
    return value != old;
}

bool button(Rectangle rect, ButtonState& st, const char* label, float dt,
            int font_size, const Font& font) {
    const Vector2 mouse = GetMousePosition();
    const bool hovered = CheckCollisionPointRec(mouse, rect);
    const bool pressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    const bool released = IsMouseButtonReleased(MOUSE_BUTTON_LEFT);

    bool clicked = false;
    if (pressed && hovered) {
        st.pressing = true;
        st.press_t = 1.0f;
    }
    if (released) {
        clicked = st.pressing && hovered;
        st.pressing = false;
        st.press_t = 0.0f;
        st.hover_t = approach(st.hover_t, hovered ? 1.0f : 0.0f, dt);
    } else {
        st.press_t = approach(st.press_t, st.pressing ? 1.0f : 0.0f, dt, 18.0f);
        st.hover_t = approach(st.hover_t, hovered ? 1.0f : 0.0f, dt);
    }

    // Flat feedback: hover tint, press tint, border/text brightening. No
    // shadows, no gradients (minimalist translation, FR-015).
    if (st.press_t > 0.02f) {
        Color c = theme::kActiveTint;
        c.a = static_cast<unsigned char>(255.0f * std::min(1.0f, st.press_t));
        DrawRectangleRec(rect, c);
    } else if (st.hover_t > 0.02f) {
        Color c = theme::kHoverTint;
        c.a = static_cast<unsigned char>(255.0f * st.hover_t);
        DrawRectangleRec(rect, c);
    }
    const Color border = ColorLerp(theme::kBorder, theme::kTextDim, st.hover_t);
    DrawRectangleLinesEx(rect, 1.0f, border);
    const Color text = ColorLerp(theme::kText, theme::kTextBright,
                                 std::max(st.hover_t, st.press_t));
    const int text_w = measure_text(font, label, font_size);
    draw_text(font, label,
              static_cast<int>(rect.x + (rect.width - text_w) * 0.5f),
              static_cast<int>(rect.y + (rect.height - font_size) * 0.5f), font_size,
              text);
    return clicked;  // U8 m2: draw on the release frame too (no 1-frame flicker)
}

bool hue_strip(Rectangle rect, HueState& st, ModeColor& color, float dt) {
    const Vector2 mouse = GetMousePosition();
    const bool hovered = CheckCollisionPointRec(mouse, rect);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hovered) st.dragging = true;
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) st.dragging = false;
    st.hover_t = approach(st.hover_t, (hovered || st.dragging) ? 1.0f : 0.0f, dt);

    const ModeColor before = color;
    if (st.dragging && rect.width > 1.0f) {
        double h, s, v;
        simulation::rgb_to_hsv(color, h, s, v);
        const float t = std::clamp((mouse.x - rect.x) / rect.width, 0.0f, 1.0f);
        color = simulation::hsv_to_rgb(static_cast<double>(t), s, v);  // keep S/V
    }

    // Rainbow: 48 segments of fixed-S/V hue — raylib primitives only (FR-007).
    constexpr int kSegments = 48;
    const float seg_w = rect.width / kSegments;
    for (int i = 0; i < kSegments; ++i) {
        const ModeColor seg =
            simulation::hsv_to_rgb(static_cast<double>(i) / kSegments, 0.85, 0.95);
        DrawRectangleRec(Rectangle{rect.x + seg_w * i, rect.y, seg_w + 1.0f, rect.height},
                         color_of(seg));
    }

    // Marker: current hue, brightened on hover; dark edging keeps it visible
    // over any hue.
    double h = 0.0, s = 0.0, v = 0.0;
    simulation::rgb_to_hsv(color, h, s, v);
    const float marker_x = rect.x + static_cast<float>(h) * rect.width;
    const float over = 3.0f;
    DrawRectangle(static_cast<int>(marker_x) - 2, static_cast<int>(rect.y) - over, 4,
                  static_cast<int>(rect.height) + over * 2, Color{20, 20, 20, 200});
    const Color marker = ColorLerp(Color{235, 235, 235, 255}, WHITE, st.hover_t);
    DrawRectangle(static_cast<int>(marker_x) - 1, static_cast<int>(rect.y) - over + 1, 2,
                  static_cast<int>(rect.height) + over * 2 - 2, marker);
    return !(color == before);
}

const std::array<ModeColor, kSwatchCount>& swatch_colors() {
    // 8 vivid hues + 4 dark/warm neutrals. Curated, stable order (FR-007).
    static const std::array<ModeColor, kSwatchCount> kSwatches{{
        {1.00f, 0.30f, 0.32f},  // red
        {1.00f, 0.58f, 0.22f},  // orange
        {0.98f, 0.85f, 0.30f},  // yellow
        {0.45f, 0.88f, 0.45f},  // green
        {0.30f, 0.88f, 0.80f},  // teal
        {0.35f, 0.62f, 1.00f},  // blue
        {0.62f, 0.45f, 1.00f},  // violet
        {0.95f, 0.40f, 0.85f},  // magenta
        {0.10f, 0.10f, 0.12f},  // charcoal
        {0.32f, 0.36f, 0.42f},  // slate
        {0.48f, 0.44f, 0.38f},  // warm gray
        {0.86f, 0.83f, 0.76f},  // bone
    }};
    return kSwatches;
}

int swatch_strip(Rectangle rect, std::array<float, kSwatchCount>& hover_t, float dt) {
    const Vector2 mouse = GetMousePosition();
    constexpr float kGap = 3.0f;
    const float size =
        std::min(rect.height, (rect.width - kGap * (kSwatchCount - 1)) / kSwatchCount);
    int clicked = -1;
    const bool pressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    for (int i = 0; i < kSwatchCount; ++i) {
        const float x = rect.x + (size + kGap) * i;
        const Rectangle swatch{x, rect.y, size, size};
        const bool hovered = CheckCollisionPointRec(mouse, swatch);
        hover_t[i] = approach(hover_t[i], hovered ? 1.0f : 0.0f, dt);
        if (pressed && hovered) clicked = i;

        DrawRectangleRec(swatch, color_of(swatch_colors()[i]));
        const Color border = ColorLerp(theme::kBorder, theme::kAccent, hover_t[i]);
        DrawRectangleLinesEx(Rectangle{x - 0.5f, rect.y - 0.5f, size + 1.0f, size + 1.0f},
                             1.0f, border);
    }
    return clicked;
}

bool text_field(Rectangle rect, TextFieldState& st, std::string& text, float dt,
                int max_len, const char* placeholder, const Font& font) {
    const Vector2 mouse = GetMousePosition();
    const bool inside = CheckCollisionPointRec(mouse, rect);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        st.focused = inside;  // click elsewhere blurs (panel/toolbar included)
    }

    bool changed = false;
    if (st.focused) {
        int c = 0;
        while ((c = GetCharPressed()) > 0) {
            if (c >= 32 && c <= 126 && static_cast<int>(text.size()) < max_len) {
                text.push_back(static_cast<char>(c));
                changed = true;
            }
        }
        if (IsKeyPressed(KEY_BACKSPACE) && !text.empty()) {
            text.pop_back();
            changed = true;
        }
        st.caret_t += dt;
    }

    DrawRectangleRec(rect, theme::kSurface);
    DrawRectangleLinesEx(rect, 1.0f, st.focused ? theme::kAccent : theme::kBorder);
    const int text_x = static_cast<int>(rect.x) + theme::kSpace2;
    const int text_y = static_cast<int>(rect.y + (rect.height - theme::kFontBody) * 0.5f);
    if (text.empty() && placeholder != nullptr && !st.focused) {
        draw_text(font, placeholder, text_x, text_y, theme::kFontBody,
                  ColorLerp(theme::kTextDim, theme::kBackdrop, 0.45f));
    } else {
        draw_text(font, text.c_str(), text_x, text_y, theme::kFontBody, theme::kText);
    }
    if (st.focused && std::fmod(st.caret_t, 1.06f) < 0.58f) {
        const int caret_x =
            text_x + measure_text(font, text.c_str(), theme::kFontBody) + 1;
        DrawRectangle(caret_x, static_cast<int>(rect.y) + 6, 1,
                      static_cast<int>(rect.height) - 12, theme::kTextBright);
    }
    return changed;
}

}  // namespace luma::ui