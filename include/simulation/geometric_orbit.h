#pragma once

#include <vector>

#include "raylib.h"
#include "simulation/mode.h"

namespace luma::simulation {

// Mode D (FR-005): concentric rings of orbiting polygon outlines with varied
// angular speeds and directions, layered depth (size/alpha), a pulsing core,
// faint orbit paths, and restrained neon glow. Positions are pure functions
// of simulation time, so transforms are smooth and strictly dt-driven.
class GeometricOrbit final : public Mode {
public:
    struct Element {
        Vector2 position{};
        float rotation = 0.0f;
        float size = 0.0f;
        float alpha = 1.0f;
        float color_mix = 0.5f;
        int sides = 6;
    };

    const char* name() const override { return "geometric_orbit"; }
    void init() override;
    void set_parameters(const ModeParameters& params) override;
    const ModeParameters& parameters() const override { return params_; }
    void update(double dt) override;
    void draw(RenderTexture2D target) override;
    void reset() override;
    Rectangle bounds() const override { return kSimBounds; }
    double elapsed() const noexcept { return time_; }  // finite-state check (verification)

    // Active orbiting elements; exposed for verification.
    const std::vector<Element>& elements() const noexcept { return elements_; }

private:
    static constexpr int kModeIndex = 3;      // order in kModeParamRanges
    static constexpr int kMaxRings = 12;
    static constexpr int kMaxPerRing = 24;
    static constexpr int kMaxElements = kMaxRings * kMaxPerRing;  // 288

    struct Ring {
        float radius = 0.0f;
        float angular_speed = 0.0f;  // rad/s; sign = direction
        float phase = 0.0f;
        float spin = 0.0f;           // self-rotation rad/s
        float size = 10.0f;          // virtual px
        float alpha = 1.0f;
        float color_mix = 0.5f;
        int sides = 6;
        int count = 6;
    };

    void rebuild_rings();

    ModeParameters params_{};
    std::vector<Ring> rings_;
    std::vector<Element> elements_;  // reserved to kMaxElements in init()
    double time_ = 0.0;
};

}  // namespace luma::simulation