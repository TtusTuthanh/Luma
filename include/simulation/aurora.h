#pragma once

#include <string>

#include "raylib.h"
#include "rendering/shaders.h"
#include "simulation/mode.h"

namespace luma::simulation {

// Mode C (FR-004): shader-based night-sky aurora — multiple vertical light
// curtains from fbm noise with horizontal sway, vertical drift, translucent
// additive gradients, a soft bloom rolloff, and a faint periodic starfield
// over a dark background.
class Aurora final : public Mode {
public:
    const char* name() const override { return "aurora"; }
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
    static constexpr int kModeIndex = 2;  // order in kModeParamRanges

    ModeParameters params_{};
    std::string load_error_;
    rendering::ShaderAsset shader_;
    int loc_time_ = -1;
    int loc_curtains_ = -1;
    int loc_glow_ = -1;
    int loc_distortion_ = -1;
    int loc_primary_ = -1;
    int loc_secondary_ = -1;
    int loc_background_ = -1;
    int loc_resolution_ = -1;
    double time_ = 0.0;
};

}  // namespace luma::simulation