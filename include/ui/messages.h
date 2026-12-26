#pragma once

#include <array>
#include <string>

#include "raylib.h"
#include "ui/theme.h"

// Transient error/success surface (T005, FR-013): every failure the app hits
// (export, presets, name sanitization) lands here as a visible, dismissible,
// auto-expiring message drawn over the canvas. Fixed capacity and stack
// buffers only — no hot-loop allocation (NFR-003).

namespace luma::ui {

class MessageBoard {
public:
    void push_error(const std::string& text);
    void push_success(const std::string& text);

    // Ages messages, drops expired ones, draws the stack over `canvas_rect`
    // (bottom-left, newest at the bottom), fade in/out via alpha (NFR-001:
    // dt-driven, frame-rate independent). A click on a message dismisses it.
    void draw(const Rectangle& canvas_rect, float dt, const Font& font);

    // Verification support (hidden --selftest-actions, U8 F-9): true when a
    // live (unexpired) message containing `substr` of the given kind is on
    // the board. Read-only; no drawing involved.
    bool has_live_message(const std::string& substr, bool error) const;

private:
    struct Message {
        std::string text;
        bool error = false;
        float age = 0.0f;
        bool alive = false;
    };

    static constexpr int kCapacity = 3;
    static constexpr float kHoldSeconds = 3.6f;
    static constexpr float kFadeSeconds = 0.30f;
    static constexpr int kFontSize = theme::kFontSmall;

    void push(const std::string& text, bool error);

    std::array<Message, kCapacity> messages_{};
};

}  // namespace luma::ui