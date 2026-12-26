#include "ui/messages.h"

#include <algorithm>

#include "ui/text.h"

namespace luma::ui {

void MessageBoard::push(const std::string& text, bool error) {
    // Reuse a dead slot; if all are alive, replace the oldest (lowest capacity
    // pressure: std::string assignment may allocate, but pushes are rare user
    // actions, never hot-loop work).
    Message* slot = nullptr;
    float oldest_age = -1.0f;
    for (Message& m : messages_) {
        if (!m.alive) {
            slot = &m;
            break;
        }
        if (m.age > oldest_age) {
            oldest_age = m.age;
            slot = &m;
        }
    }
    if (slot == nullptr) return;  // unreachable with kCapacity > 0
    slot->text = text;
    slot->error = error;
    slot->age = 0.0f;
    slot->alive = true;
}

void MessageBoard::push_error(const std::string& text) { push(text, true); }

void MessageBoard::push_success(const std::string& text) { push(text, false); }

bool MessageBoard::has_live_message(const std::string& substr, bool error) const {
    for (const Message& m : messages_) {
        if (m.alive && m.error == error && m.text.find(substr) != std::string::npos) {
            return true;
        }
    }
    return false;
}

void MessageBoard::draw(const Rectangle& canvas_rect, float dt, const Font& font) {
    const float total = kHoldSeconds + kFadeSeconds;
    int row = 0;  // 0 = bottom (newest visible), grows upward
    for (Message& m : messages_) {
        if (!m.alive) continue;
        m.age += dt;
        if (m.age >= total) {
            m.alive = false;
            continue;
        }
        // Fade in over kFadeSeconds, hold, fade out over the last kFadeSeconds.
        float alpha = 1.0f;
        if (m.age < kFadeSeconds) {
            alpha = m.age / kFadeSeconds;
        } else if (m.age > total - kFadeSeconds) {
            alpha = (total - m.age) / kFadeSeconds;
        }
        alpha = std::clamp(alpha, 0.0f, 1.0f);

        const int text_w = measure_text(font, m.text.c_str(), kFontSize);
        const int bar_w = std::min(text_w + theme::kSpace3 * 2,
                                   static_cast<int>(canvas_rect.width) - theme::kSpace4 * 2);
        const int bar_h = kFontSize + theme::kSpace2 + theme::kSpace1;
        const int x = static_cast<int>(canvas_rect.x) + theme::kSpace4;
        const int y = static_cast<int>(canvas_rect.y + canvas_rect.height) -
                      theme::kSpace4 - (row + 1) * (bar_h + theme::kSpace1) + theme::kSpace1;
        const Rectangle bar{static_cast<float>(x), static_cast<float>(y),
                            static_cast<float>(std::max(0, bar_w)),
                            static_cast<float>(bar_h)};

        Color bg = theme::kToastBg;
        bg.a = static_cast<unsigned char>(bg.a * alpha);
        DrawRectangleRec(bar, bg);
        Color fg = m.error ? theme::kErrorText : theme::kSuccessText;
        fg.a = static_cast<unsigned char>(static_cast<float>(fg.a) * alpha);
        draw_text(font, m.text.c_str(), x + theme::kSpace3,
                  y + (bar_h - kFontSize) / 2, kFontSize, fg);

        // Dismissible: a click on the visible bar removes it (FR-013).
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
            CheckCollisionPointRec(GetMousePosition(), bar)) {
            m.alive = false;
        }
        ++row;
    }
}

}  // namespace luma::ui