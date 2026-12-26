#pragma once

#include <chrono>
#include <memory>
#include <random>
#include <string>

#include "app/state.h"
#include "config/preset.h"
#include "rendering/renderer.h"
#include "simulation/mode.h"
#include "ui/ui.h"

namespace luma::app {

// App owns the window, the AppState, the UI facade, and the frame loop
// (Constitution II); it is the only module that knows about all others.
class App {
public:
    App() = default;

    // Creates the window, runs the delta-time loop until window close or ESC,
    // and shuts down cleanly (NFR-005). Returns the process exit code.
    // auto_close_after_seconds > 0: programmatic clean close after that many
    // seconds of wall time (hidden verification flag, see --exit-after).
    // selftest_actions: hidden verification flag (see --selftest-actions) —
    // after the first rendered frame, exercises every wired UI action once
    // through the real callback path (mode switches, randomize, fullscreen,
    // export, preset save/load incl. error paths, live resize) and closes
    // after ~30 more frames so toast drawing runs too. Any crash surfaces as
    // a non-zero exit.
    // perf_seconds_per_mode > 0: hidden verification flag (see --perf) —
    // measures sustained per-mode frame times at 1920x1080 (T018/T038 gate)
    // and prints the SC-001 table; returns 0 when every mode holds >= 55 FPS
    // average, 1 otherwise.
    int run(double auto_close_after_seconds = -1.0, bool selftest_actions = false,
            double perf_seconds_per_mode = -1.0);

private:
    // Toolbar path: rebuilds the active mode (T017). AppState persists; the
    // new mode gets its own parameter defaults (US1 scenario 2). Same-mode
    // calls are no-ops.
    void switch_mode(ModeId id);

    // Preset path (FR-011 round-trip fidelity): applies a validated preset
    // EXACTLY — no extras reset, even when the mode changes. Returns false
    // (and pushes an error toast) when the apply is rejected, so the caller
    // never reports success for a failed apply (U8 F-2).
    bool apply_preset(const config::Preset& preset);

    // FR-008: coherent randomization of the active mode's parameters.
    void randomize();
    // FR-010: scene-only PNG export to exports/luma_<mode>_<timestamp>.png.
    void export_png();
    // FR-011: sanitized-name JSON preset save.
    void save_preset(const std::string& raw_name);
    // FR-012: validated JSON preset load (state untouched on rejection).
    void load_preset(const std::string& file_name);

    // T018/T038 performance gate (hidden --perf flag): sustained frame-time
    // measurement per mode at 1920x1080; prints the SC-001 table + startup
    // time (SC-006) and closes cleanly.
    int run_perf(double seconds_per_mode,
                 std::chrono::steady_clock::time_point startup_t0);

    AppState state_;
    rendering::Renderer renderer_;
    std::unique_ptr<simulation::Mode> mode_;
    ui::Ui ui_;
    ui::Actions actions_;
    Font font_{};                            // bundled UI font (T002/T024)
    simulation::ModeParameters last_pushed_;  // dirty-check snapshot (param push)
    std::mt19937 rng_{std::random_device{}()};
};

}  // namespace luma::app