#pragma once

#include <filesystem>
#include <string>

#include "raylib.h"

// Startup asset gate (T002; FR-013; spec edge case "missing fonts/shaders at
// startup"): the app MUST NOT start in a broken visual state. main.cpp calls
// check_required_assets() before any window exists; a missing file yields a
// clear message and a non-zero exit. Paths resolve at runtime against the
// executable's directory (an assets/ folder next to luma.exe), so binaries
// run from any machine and any working directory — no build-time path baked in.

namespace luma::app::assets {

// Assets ship next to the executable: an assets/ folder beside luma.exe.
// GetApplicationDirectory() is the exe's own directory and works before any
// window exists (main.cpp gates assets before InitWindow).
inline std::filesystem::path root() {
    return std::filesystem::path(GetApplicationDirectory()) / "assets";
}

// Bundled UI font — the ONLY font (T024: bundled font only, no default or
// system font). License: SIL OFL 1.1, see assets/fonts/OFL.txt.
inline constexpr const char* kFontRelPath = "fonts/Barlow-Regular.ttf";

// Fragment shaders the shader-based modes load (fluid waves, aurora).
inline constexpr const char* const kRequiredShaderRelPaths[2] = {
    "shaders/waves.frag", "shaders/aurora.frag"};

// Absolute path of a repo-relative asset path.
std::string path_of(const char* rel_path);

// True when every required asset exists as a regular file; on failure
// `first_missing` receives the first missing absolute path (the caller
// surfaces it verbatim — Constitution VI: never fail silently).
bool check_required_assets(std::string& first_missing);

}  // namespace luma::app::assets