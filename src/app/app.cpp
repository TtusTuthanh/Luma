#include "app/app.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <string>
#include <vector>

#include "app/asset_check.h"
#include "app/mode_factory.h"
#include "config/preset_io.h"
#include "config/randomize.h"
#include "raylib.h"
#include "simulation/delta_time.h"
#include "simulation/parameters.h"
#include "ui/layout.h"

namespace luma::app {
namespace {

constexpr int kDefaultWidth = 1280;
constexpr int kDefaultHeight = 720;
constexpr const char* kWindowTitle = "Luma";

int mode_index(ModeId id) { return static_cast<int>(id); }

Color to_raylib(const ColorSpec& color) {
    const auto channel = [](float v) {
        return static_cast<unsigned char>(std::clamp(v, 0.0f, 1.0f) * 255.0f + 0.5f);
    };
    return Color{channel(color.r), channel(color.g), channel(color.b), 255};
}

// AppState palette <-> preset schema colors.
config::RgbColor to_spec_rgb(const ColorSpec& c) {
    return config::RgbColor{{c.r, c.g, c.b}};
}

ColorSpec from_spec_rgb(const config::RgbColor& c) {
    return ColorSpec{c.rgb[0], c.rgb[1], c.rgb[2]};
}

Rectangle to_rectangle(const ui::Region& r) {
    return Rectangle{static_cast<float>(r.x), static_cast<float>(r.y),
                     static_cast<float>(r.w), static_cast<float>(r.h)};
}

}  // namespace

void App::switch_mode(ModeId id) {
    if (mode_ && id == state_.active_mode) return;
    auto next = create_mode(id);
    if (!next) {
        TraceLog(LOG_WARNING, "Luma: unknown mode id %d", mode_index(id));
        return;
    }
    next->init();
    if (const char* err = next->load_error()) {
        ui_.messages().push_error(err);  // U8 F-1: surface shader load failure
    }
    mode_ = std::move(next);  // previous mode released here; no leaks (NFR-005)
    state_.active_mode = id;
    // Global controls + palette persist (US1 scenario 2); the new mode starts
    // with its own extras defaults.
    simulation::apply_extras_defaults(state_.parameters, mode_index(id));
    mode_->set_parameters(state_.parameters);
}

bool App::apply_preset(const config::Preset& preset) {
    // mode_id was validated into [0, kModeCount) by load_preset (FR-012).
    const ModeId id = static_cast<ModeId>(preset.mode_id);
    simulation::ModeParameters params;
    params.speed = preset.speed;
    params.density = preset.density;
    for (int i = 0; i < simulation::kModeExtraCount; ++i) {
        params.extras[i] = preset.extras[i];
    }
    params.primary = from_spec_rgb(preset.primary);
    params.secondary = from_spec_rgb(preset.secondary);
    params.background = from_spec_rgb(preset.background);
    params = simulation::clamp_parameters(params, preset.mode_id);  // defensive

    if (id != state_.active_mode) {
        auto next = create_mode(id);
        if (!next) {
            ui_.messages().push_error("Preset references an unavailable mode.");
            return false;  // U8 F-2: caller must not report success
        }
        next->init();
        if (const char* err = next->load_error()) {
            ui_.messages().push_error(err);  // U8 F-1: surface shader load failure
        }
        mode_ = std::move(next);
        state_.active_mode = id;
    }
    // Exact application — no extras reset — for round-trip fidelity (SC-003).
    state_.parameters = params;
    mode_->set_parameters(params);
    return true;
}

void App::randomize() {
    // The active mode is preserved structurally: randomize_parameters takes a
    // mode index for range lookups only and never changes one (FR-008a). The
    // dirty-check below pushes the new parameters into the mode.
    config::randomize_parameters(state_.parameters, mode_index(state_.active_mode), rng_);
}

void App::export_png() {
    namespace fs = std::filesystem;
    const fs::path dir{config::exports_directory()};
    std::error_code ec;
    fs::create_directories(dir, ec);
    if (ec) {
        ui_.messages().push_error("Export failed (cannot create " + dir.string() +
                                  "): " + ec.message());
        return;
    }
    const auto now = std::chrono::system_clock::now();
    const std::time_t tt = std::chrono::system_clock::to_time_t(now);
    std::tm parts{};
#if defined(_WIN32)
    localtime_s(&parts, &tt);
#else
    if (const std::tm* lp = std::localtime(&tt)) parts = *lp;
#endif
    char stamp[24];
    std::snprintf(stamp, sizeof(stamp), "%04d%02d%02d_%02d%02d%02d",
                  parts.tm_year + 1900, parts.tm_mon + 1, parts.tm_mday, parts.tm_hour,
                  parts.tm_min, parts.tm_sec);
    const fs::path file =
        dir / ("luma_" + std::string(mode_->name()) + "_" + stamp + ".png");
    // The scene RT holds the last completed scene; UI was never drawn into it
    // (FR-010: scene only). Failures surface with the attempted path AND the
    // reason (U8 F-6: disk-full vs GL capture) so the toast is actionable.
    std::string reason;
    if (renderer_.export_png(file.string(), &reason)) {
        ui_.messages().push_success("Exported " + file.string());
    } else {
        ui_.messages().push_error("Export failed (" + reason + "): " + file.string());
    }
}

void App::save_preset(const std::string& raw_name) {
    const std::string name = config::sanitize_preset_name(raw_name);
    if (name.empty()) {
        ui_.messages().push_error("Preset name is empty or unusable.");
        return;
    }
    const auto path =
        std::filesystem::path(config::presets_directory()) / (name + ".json");
    config::Preset preset;
    preset.mode_id = mode_index(state_.active_mode);
    preset.speed = state_.parameters.speed;
    preset.density = state_.parameters.density;
    for (int i = 0; i < simulation::kModeExtraCount; ++i) {
        preset.extras[i] = state_.parameters.extras[i];
    }
    preset.primary = to_spec_rgb(state_.parameters.primary);
    preset.secondary = to_spec_rgb(state_.parameters.secondary);
    preset.background = to_spec_rgb(state_.parameters.background);
    const config::SaveResult result = config::save_preset(path.string(), preset);
    if (result.ok) {
        ui_.presets().needs_rescan = true;
        ui_.messages().push_success("Saved " + path.string());
    } else {
        ui_.messages().push_error("Preset save failed: " + result.error);
    }
}

void App::load_preset(const std::string& file_name) {
    // Names come from list_presets (real directory entries); the separator
    // check is a belt-and-braces traversal guard.
    if (file_name.find('/') != std::string::npos ||
        file_name.find('\\') != std::string::npos) {
        ui_.messages().push_error("Invalid preset name.");
        return;
    }
    const auto path = std::filesystem::path(config::presets_directory()) / file_name;
    const config::LoadResult result = config::load_preset(path.string());
    if (!result.ok) {
        ui_.messages().push_error("Preset load failed: " + result.error);
        return;  // FR-012: current state untouched on rejection
    }
    // U8 F-2: success toast only when the apply actually succeeded; the
    // rejection path inside apply_preset already pushed an error toast.
    if (apply_preset(result.preset)) {
        ui_.messages().push_success("Loaded " + path.string());
    }
}

int App::run(double auto_close_after_seconds, bool selftest_actions,
             double perf_seconds_per_mode) {
    const auto startup_t0 = std::chrono::steady_clock::now();  // SC-006 clock

    // Resizable window (NFR-002/T023/T036): raylib windows are NOT resizable
    // without this flag — the GLFW backend hints GLFW_RESIZABLE=FALSE and the
    // RGFW backend applies RGFW_NO_RESIZE when it is absent. The layout
    // reflow and render-target recreation depend on live resize working.
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(kDefaultWidth, kDefaultHeight, kWindowTitle);

    // Bundled UI font (T002/T024): existence was gated at startup by
    // assets::check_required_assets (main.cpp, before any window); a parse
    // failure here must still not start in a broken visual state.
    font_ = LoadFont(assets::path_of(assets::kFontRelPath).c_str());
    if (font_.texture.id == 0) {
        TraceLog(LOG_ERROR, "Luma: failed to load bundled font: %s",
                 assets::path_of(assets::kFontRelPath).c_str());
        CloseWindow();
        return 1;
    }
    ui_.set_font(font_);

    // Directory policy (plan.md Storage): presets/ and exports/ are
    // exe-relative, overridable via config.
    config::set_data_base_directory(GetApplicationDirectory());

    if (!mode_) {
        mode_ = create_mode(state_.active_mode);
        if (!mode_) {
            TraceLog(LOG_ERROR, "Luma: failed to create initial mode %d",
                     mode_index(state_.active_mode));
            CloseWindow();
            return 1;
        }
        mode_->init();
        if (const char* err = mode_->load_error()) {
            ui_.messages().push_error(err);  // U8 F-1: surface shader load failure
        }
        simulation::apply_extras_defaults(state_.parameters, mode_index(state_.active_mode));
        mode_->set_parameters(state_.parameters);
    }
    last_pushed_ = state_.parameters;

    // U8 F-9: --selftest-actions records every action's outcome; a failed
    // action makes the process exit non-zero (see the frames == 2 block).
    bool selftest_ok = true;

    // Wire UI actions ONCE (lambdas capture `this` — no per-frame allocation,
    // NFR-003). The interim dev keys (Tab/1-4) are gone: the toolbar's mode
    // tabs are the real selector now (Constitution IV: no leftover debug code).
    actions_.switch_mode = [this](ModeId id) { switch_mode(id); };
    actions_.randomize = [this] { randomize(); };
    actions_.toggle_fullscreen = [this] { ToggleFullscreen(); };
    actions_.export_png = [this] { export_png(); };
    actions_.save_preset = [this](const std::string& raw) { save_preset(raw); };
    actions_.load_preset = [this](const std::string& file) { load_preset(file); };

    if (perf_seconds_per_mode > 0.0) {
        return run_perf(perf_seconds_per_mode, startup_t0);
    }

    double elapsed = 0.0;
    int frames = 0;
    while (!WindowShouldClose()) {
        if (IsKeyPressed(KEY_ESCAPE)) {
            break;
        }
        ++frames;

        // Shared dt ceiling (NFR-001, T008): every mode receives clamped dt.
        const double dt = simulation::clamp_dt(static_cast<double>(GetFrameTime()));
        elapsed += dt;
        if (auto_close_after_seconds > 0.0 && elapsed >= auto_close_after_seconds) {
            break;  // verification path: same clean shutdown as WM_CLOSE
        }

        // Three regions (FR-014): dominant canvas, right-docked panel, top
        // toolbar. The scene target follows the canvas size (NFR-002).
        const ui::Layout layout = ui::compute_layout(GetScreenWidth(), GetScreenHeight());

        // Push parameter changes (sliders, color picker, randomize, preset
        // load) into the active mode only when something moved. Mode-side
        // set_parameters is runtime-safe by construction: particles re-count
        // (positions persist), orbits rebuild deterministically, shader modes
        // just store.
        if (!(state_.parameters == last_pushed_)) {
            mode_->set_parameters(state_.parameters);
            last_pushed_ = state_.parameters;
        }

        // Simulation: delta-time advance of the active mode (NFR-001).
        mode_->update(dt);

        // Scene pass: the mode draws into the rendering-layer target; the
        // renderer clears it to the background color (T004 contract).
        renderer_.ensure_target(layout.canvas.w, layout.canvas.h);
        renderer_.begin_scene(to_raylib(state_.parameters.background));
        mode_->draw(renderer_.target());
        renderer_.end_scene();

        // Screen pass: present the canvas region, then the UI overlay (input +
        // drawing; mutations land in the dirty-check above next frame).
        BeginDrawing();
        renderer_.present(to_rectangle(layout.canvas));
        ui_.frame(state_, actions_, layout, static_cast<float>(dt));
        EndDrawing();

        // Hidden verification path (--selftest-actions): after the first
        // rendered frame, exercise every wired action once through the real
        // callback path, then close so toast drawing runs too. U8 F-9: every
        // action's outcome is recorded; any failure exits non-zero.
        if (selftest_actions && frames == 2) {
            const auto record = [this, &selftest_ok](const char* action, bool outcome_ok) {
                std::printf("[selftest-actions] %-46s %s\n", action,
                            outcome_ok ? "ok" : "FAILED");
                if (!outcome_ok) selftest_ok = false;
            };
            // Randomize outcome = parameters still inside declared ranges.
            const auto params_in_ranges = [this]() {
                const simulation::ModeParameters& p = state_.parameters;
                if (!(p.speed >= simulation::kGlobalParamRanges[0].min &&
                      p.speed <= simulation::kGlobalParamRanges[0].max)) {
                    return false;
                }
                if (!(p.density >= simulation::kGlobalParamRanges[1].min &&
                      p.density <= simulation::kGlobalParamRanges[1].max)) {
                    return false;
                }
                for (int i = 0; i < simulation::kModeExtraCount; ++i) {
                    const simulation::ParamRange& r =
                        simulation::kModeParamRanges[mode_index(state_.active_mode)][i];
                    if (!(p.extras[i] >= r.min && p.extras[i] <= r.max)) return false;
                }
                return true;
            };
            for (int i = 0; i < simulation::kModeCount; ++i) {
                actions_.switch_mode(static_cast<ModeId>(i));
                record("switch_mode", state_.active_mode == static_cast<ModeId>(i) && mode_);
            }
            // U8 M1 regression: repeated switches must release the outgoing
            // mode's GPU resources (trail RT / shaders) without crashing.
            for (int i = 0; i < 10; ++i) {
                actions_.switch_mode(static_cast<ModeId>(i % simulation::kModeCount));
            }
            record("switch_mode x10 loop (RT-leak regression)", mode_ != nullptr);
            actions_.randomize();
            record("randomize", params_in_ranges());
            actions_.randomize();
            record("randomize (2nd)", params_in_ranges());
            actions_.toggle_fullscreen();
            record("toggle_fullscreen on", IsWindowFullscreen());
            actions_.toggle_fullscreen();
            record("toggle_fullscreen off", !IsWindowFullscreen());
            actions_.export_png();
            record("export_png", ui_.messages().has_live_message("Exported", false));
            actions_.save_preset("u5 selftest preset!");
            record("save_preset", ui_.messages().has_live_message("Saved", false));
            actions_.load_preset("u5-selftest-preset.json");
            record("load_preset", ui_.messages().has_live_message("Loaded", false));
            actions_.load_preset("no_such_file.json");  // FR-013 error path
            record("load_preset error path", ui_.messages().has_live_message("load failed", true));
            actions_.save_preset("");                   // empty-name error path
            record("save_preset empty-name error path",
                   ui_.messages().has_live_message("empty", true));
            std::printf("[selftest-actions] %s\n",
                        selftest_ok ? "all actions ok" : "ACTION FAILURE(S) RECORDED");
        }
        // T036 typical session: live resize exercises the NFR-002 reflow path
        // (layout recompute + render-target recreation) mid-animation.
        if (selftest_actions && frames == 10) {
            SetWindowSize(900, 600);
        }
        if (selftest_actions && frames == 12) {
            std::printf("[selftest-actions] window after resize: %dx%d (expected 900x600)\n",
                        GetScreenWidth(), GetScreenHeight());
        }
        if (selftest_actions && frames == 20) {
            SetWindowSize(kDefaultWidth, kDefaultHeight);
        }
        if (selftest_actions && frames > 32) {
            break;
        }
    }

    // Release GPU resources while the GL context is still alive; the
    // Renderer destructor's unload() is then a no-op (NFR-005). U8 M1/F-8:
    // the mode's GPU resources (trail RT, shaders) die here too, BEFORE
    // CloseWindow tears the context down.
    mode_.reset();
    renderer_.unload();
    if (font_.texture.id > 0) UnloadFont(font_);
    CloseWindow();
    return (selftest_actions && !selftest_ok) ? 1 : 0;  // U8 F-9
}

int App::run_perf(double seconds_per_mode,
                  std::chrono::steady_clock::time_point startup_t0) {
    // SC-001/NFR-007 gate resolution: 1920x1080 windowed, default parameters,
    // all four modes in sequence. Vsync is off by default in this app, so
    // GetFrameTime reflects raw sustained frame pacing (no display cap).
    SetWindowSize(1920, 1080);
    std::printf("perf: window %dx%d | %.1fs measured per mode | vsync %s\n",
                GetScreenWidth(), GetScreenHeight(), seconds_per_mode,
                IsWindowState(FLAG_VSYNC_HINT) ? "on" : "off");
    std::printf("mode              | frames |  avg ms |  p95 ms |  max ms |  avg FPS | p95 FPS | >=55 FPS\n");

    bool all_pass = true;
    bool startup_printed = false;
    std::vector<double> frame_ms;
    frame_ms.reserve(20000);

    for (int m = 0; m < simulation::kModeCount; ++m) {
        switch_mode(static_cast<ModeId>(m));
        frame_ms.clear();
        const auto mode_t0 = std::chrono::steady_clock::now();
        int warmup = 0;
        while (!WindowShouldClose()) {
            const double ft = GetFrameTime();
            const double dt = simulation::clamp_dt(ft);

            // Same per-frame body as the main loop (no parameter dirty-check:
            // nothing mutates parameters during a measured run).
            const ui::Layout layout =
                ui::compute_layout(GetScreenWidth(), GetScreenHeight());
            mode_->update(dt);
            renderer_.ensure_target(layout.canvas.w, layout.canvas.h);
            renderer_.begin_scene(to_raylib(state_.parameters.background));
            mode_->draw(renderer_.target());
            renderer_.end_scene();
            BeginDrawing();
            renderer_.present(to_rectangle(layout.canvas));
            ui_.frame(state_, actions_, layout, static_cast<float>(dt));
            EndDrawing();

            if (!startup_printed) {
                startup_printed = true;
                const auto ms =
                    std::chrono::duration_cast<std::chrono::milliseconds>(
                        std::chrono::steady_clock::now() - startup_t0)
                        .count();
                // U8 F-3: the SC-006 startup gate counts toward all_pass —
                // a startup FAIL can no longer exit 0 with "PERF PASS".
                const bool startup_ok = ms < 3000;
                all_pass = all_pass && startup_ok;
                std::printf("startup (run() -> first frame): %lld ms "
                            "(SC-006 < 3000 ms: %s)\n",
                            static_cast<long long>(ms), startup_ok ? "PASS" : "FAIL");
            }
            if (warmup < 30) {  // skip first-frame RT allocation / warm-up frames
                ++warmup;
                continue;
            }
            frame_ms.push_back(ft * 1000.0);
            const double mode_elapsed =
                std::chrono::duration<double>(std::chrono::steady_clock::now() - mode_t0)
                    .count();
            if (mode_elapsed >= seconds_per_mode) break;
        }

        if (frame_ms.empty()) {
            std::printf("%-16s | no frames measured (window closed early)\n",
                        mode_->name());
            all_pass = false;
            continue;
        }
        std::sort(frame_ms.begin(), frame_ms.end());
        double sum = 0.0;
        for (const double v : frame_ms) sum += v;
        const double avg = sum / static_cast<double>(frame_ms.size());
        const double p95 =
            frame_ms[static_cast<size_t>(0.95 * static_cast<double>(frame_ms.size() - 1))];
        const double max = frame_ms.back();
        const double avg_fps = 1000.0 / avg;
        const double p95_fps = 1000.0 / p95;
        const bool pass = avg_fps >= 55.0;
        all_pass = all_pass && pass;
        std::printf("%-16s | %6zu | %6.2f | %6.2f | %6.2f | %7.1f | %7.1f | %s\n",
                    mode_->name(), frame_ms.size(), avg, p95, max, avg_fps, p95_fps,
                    pass ? "PASS" : "FAIL");
    }

    std::printf(all_pass ? "PERF PASS (all modes >= 55 FPS average @1920x1080)\n"
                         : "PERF FAIL\n");

    mode_.reset();  // U8 M1/F-8: mode GPU resources die before CloseWindow
    renderer_.unload();
    if (font_.texture.id > 0) UnloadFont(font_);
    CloseWindow();
    return all_pass ? 0 : 1;
}

}  // namespace luma::app