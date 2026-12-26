#pragma once

#include <string>

#include "raylib.h"
#include "rendering/shaders.h"
#include "simulation/mode.h"

namespace luma::simulation {

// Mode B (FR-003): shader-based layered wave interference with procedural
// fbm domain distortion and luminous gradient bands. Every time term is an
// integer harmonic of the loop phase and the distortion samples noise along
// a circle, so the animation loops seamlessly (period = kLoopSeconds / speed).
// Owns the rendering/shaders.* helpers (T014).
class FluidWaves final : public Mode {
public:
    const char* name() const override { return "fluid_waves"; }
    void init() override;
    void set_parameters(const ModeParameters& params) override;
    const ModeParameters& parameters() const override { return params_; }
    void update(double dt) override;
    void draw(RenderTexture2D target) override;
    void reset() override;
    Rectangle bounds() const override { return kSimBounds; }
    double elapsed() const noexcept { return time_; }  // finite-state check (verification)
    // U8 F-1/F-11: shader load/uniform failure is surfaced to the user
    // (app pushes an error toast); the mode keeps its bg-only fallback.
    const char* load_error() const override {
        return load_error_.empty() ? nullptr : load_error_.c_str();
    }

private:
    static constexpr int kModeIndex = 1;          // order in kModeParamRanges
    static constexpr double kLoopSeconds = 12.0;  // seamless loop period at speed 1

    ModeParameters params_{};
    std::string load_error_;
    rendering::ShaderAsset shader_;
    int loc_time_ = -1;
    int loc_intensity_ = -1;
    int loc_layers_ = -1;
    int loc_distortion_ = -1;
    int loc_primary_ = -1;
    int loc_secondary_ = -1;
    int loc_background_ = -1;
    int loc_resolution_ = -1;
    double time_ = 0.0;
};

}  // namespace luma::simulation