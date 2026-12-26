#pragma once

#include <vector>

#include "raylib.h"
#include "simulation/mode.h"

namespace luma::simulation {

// Mode A (FR-002): a bounded particle pool advected by a value-noise flow
// field, weakly attracted to the field's center of mass, with trail
// persistence and a smooth primary->secondary color drift.
class ParticleField final : public Mode {
public:
    // Bounded pool (NFR-004): density maps into [kMinParticles, kMaxParticles].
    static constexpr int kMinParticles = 250;
    static constexpr int kMaxParticles = 4000;

    struct Particle {
        Vector2 position{};
        Vector2 velocity{};
        float phase = 0.0f;      // per-particle offset for noise/color variety
        float color_mix = 0.5f;  // primary->secondary interpolation factor
    };

    ~ParticleField() override {
        if (trail_.id != 0) UnloadRenderTexture(trail_);  // P.8/R.1: release the trail RT
    }

    const char* name() const override { return "particle_field"; }
    void init() override;
    void set_parameters(const ModeParameters& params) override;
    const ModeParameters& parameters() const override { return params_; }
    void update(double dt) override;
    void draw(RenderTexture2D target) override;
    void reset() override;
    Rectangle bounds() const override { return kSimBounds; }

    // Active particles (count bounded by density); exposed for verification.
    const std::vector<Particle>& particles() const noexcept { return particles_; }

private:
    static constexpr int kModeIndex = 0;  // order in simulation::kModeParamRanges

    void ensure_trail_target(int width, int height);

    ModeParameters params_{};
    std::vector<Particle> particles_;  // reserved to kMaxParticles in init(); no realloc after
    RenderTexture2D trail_{};          // persistent trail buffer (faded, not cleared)
    int trail_width_ = 0;
    int trail_height_ = 0;
    int active_count_ = kMinParticles;
    double time_ = 0.0;
    double last_dt_ = 1.0 / 60.0;  // trail fade is dt-aware (NFR-001)
    Vector2 center_of_mass_{};
};

}  // namespace luma::simulation