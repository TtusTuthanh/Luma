#include "ui/ui.h"

namespace luma::ui {
namespace {

Rectangle to_rect(const Region& r) {
    return Rectangle{static_cast<float>(r.x), static_cast<float>(r.y),
                     static_cast<float>(r.w), static_cast<float>(r.h)};
}

}  // namespace

void Ui::frame(app::AppState& state, const Actions& actions, const Layout& layout,
               float dt) {
    toolbar_.frame(state, actions, board_, presets_, to_rect(layout.toolbar), dt, font_);
    panel_.frame(state, actions, presets_, to_rect(layout.panel), dt, font_);
    board_.draw(to_rect(layout.canvas), dt, font_);  // toasts float above everything
}

}  // namespace luma::ui