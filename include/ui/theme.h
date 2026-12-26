#pragma once

#include "raylib.h"

// Single theme table (T022, FR-015): warm near-black chrome, muted gray type,
// subtle 1px borders, ONE restrained accent. Neon lives in the artwork only.
// minimalist-ui principles translated to raylib primitives: flat surfaces, no
// gradients, no shadows, hierarchy by size/brightness/spacing — not boxes.

namespace luma::ui::theme {

// Surfaces (slightly warm charcoal — the artwork stays neutral-cool by contrast)
inline constexpr Color kBackdrop = {16, 15, 14, 255};   // toolbar/panel chrome
inline constexpr Color kSurface = {24, 23, 21, 255};    // raised fields
inline constexpr Color kBorder = {42, 40, 37, 255};     // subtle 1px borders
inline constexpr Color kTrack = {36, 34, 32, 255};      // slider track
inline constexpr Color kFill = {96, 92, 87, 255};       // slider fill / marker

// Type
inline constexpr Color kText = {172, 168, 162, 255};        // body
inline constexpr Color kTextDim = {112, 108, 103, 255};     // labels, values
inline constexpr Color kTextBright = {233, 230, 225, 255};  // active / emphasis

// One restrained accent for active states; desaturated warm gray, never neon.
inline constexpr Color kAccent = {212, 207, 200, 255};

// Interaction tints (hover/active backgrounds)
inline constexpr Color kHoverTint = {31, 30, 28, 255};
inline constexpr Color kActiveTint = {44, 42, 39, 255};

// Toast feedback (FR-013): desaturated, quiet.
inline constexpr Color kErrorText = {199, 150, 143, 255};
inline constexpr Color kSuccessText = {160, 184, 158, 255};
inline constexpr Color kToastBg = {10, 10, 10, 216};

// Spacing scale (T024: one scale, used everywhere)
inline constexpr int kSpace1 = 4;
inline constexpr int kSpace2 = 8;
inline constexpr int kSpace3 = 12;
inline constexpr int kSpace4 = 16;
inline constexpr int kSpace5 = 24;

// Horizontal padding inside tabs/buttons — expressed as a sum of scale steps
// (T024: no ad-hoc literals; keeps the verified toolbar/button metrics).
inline constexpr int kControlPaddingH = kSpace4 + kSpace1;  // 20 px

// Metrics
inline constexpr int kToolbarHeight = 44;
inline constexpr int kPanelMinWidth = 200;
inline constexpr int kPanelMaxWidth = 288;
inline constexpr int kCanvasMinWidth = 160;
inline constexpr int kSliderRowHeight = 40;
inline constexpr int kColorRowHeight = 30;
inline constexpr int kFieldHeight = 28;
inline constexpr int kListRowHeight = 24;
inline constexpr int kMaxListRows = 8;
inline constexpr int kToolbarCompactBelow = 780;  // window width threshold

// Type sizes (hierarchy: tiny section labels < small values < body < buttons)
inline constexpr int kFontTiny = 10;
inline constexpr int kFontSmall = 11;
inline constexpr int kFontBody = 12;
inline constexpr int kFontButton = 13;

}  // namespace luma::ui::theme