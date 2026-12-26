#pragma once

#include <algorithm>

#include "ui/theme.h"  // metrics only (kToolbarHeight, panel bounds)

// Three-region layout (FR-014, T023): dominant canvas (left), fixed-width
// control panel docked right, small toolbar across the top. Edge-docked, not
// floating: regions never overlap and the canvas reflows on every resize
// (NFR-002). Pure arithmetic — no raylib calls — so it is unit-testable
// without a window (Constitution V).

namespace luma::ui {

struct Region {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;
};

struct Layout {
    Region canvas;
    Region toolbar;
    Region panel;
};

inline Layout compute_layout(int screen_w, int screen_h) {
    const int toolbar_h = theme::kToolbarHeight;
    // Panel takes ~22% of the width, bounded; degenerate widths keep the
    // canvas at least kCanvasMinWidth when the window allows it.
    int panel_w = std::clamp(screen_w * 22 / 100, theme::kPanelMinWidth,
                             theme::kPanelMaxWidth);
    panel_w = std::min(panel_w, std::max(0, screen_w - theme::kCanvasMinWidth));
    const int canvas_w = screen_w - panel_w;
    const int canvas_h = std::max(0, screen_h - toolbar_h);

    Layout l;
    l.toolbar = Region{0, 0, screen_w, toolbar_h};
    l.panel = Region{screen_w - panel_w, toolbar_h, panel_w, canvas_h};
    l.canvas = Region{0, toolbar_h, canvas_w, canvas_h};
    return l;
}

}  // namespace luma::ui