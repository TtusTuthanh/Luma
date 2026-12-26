#include "simulation/geometric_orbit.h"

#include <algorithm>
#include <cmath>

namespace luma::simulation {
namespace {

// Deterministic per-ring variety (same integer hash family as particle_field).
float ring_hash(int i, int salt) {
    unsigned int h = static_cast<unsigned int>(i) * 668265263u +
                     static_cast<unsigned int>(salt) * 2246822519u + 374761393u;
    h ^= h >> 13;
    h *= 1274126177u;
    h ^= h >> 16;
    return static_cast<float>(h) * (1.0f / 4294967296.0f);
}

unsigned char to_255(float v) {
    return static_cast<unsigned char>(std::clamp(v, 0.0f, 1.0f) * 255.0f + 0.5f);
}

float lerp_f(float a, float b, float t) { return a + (b - a) * t; }

constexpr float kTau = 6.28318530718f;
constexpr float kCenterX = kSimWidth * 0.5f;
constexpr float kCenterY = kSimHeight * 0.5f;
constexpr float kMaxOrbitRadius = 400.0f;  // keeps every element inside bounds()

}  // namespace

void GeometricOrbit::init() {
    elements_.clear();
    elements_.reserve(kMaxElements);  // once; update() never allocates (NFR-003)
    elements_.resize(kMaxElements);   // size the pool; update() shrinks within capacity
    rings_.clear();
    rings_.reserve(kMaxRings);
    time_ = 0.0;
    rebuild_rings();
}

void GeometricOrbit::set_parameters(const ModeParameters& params) {
    params_ = clamp_parameters(params, kModeIndex);
    rebuild_rings();
}

void GeometricOrbit::reset() { init(); }

void GeometricOrbit::rebuild_rings() {
    const int ring_count =
        std::clamp(static_cast<int>(std::lround(params_.extras[1])), 2, kMaxRings);
    const float radius_scale = static_cast<float>(params_.extras[0]);
    const float variation = static_cast<float>(params_.extras[2]);

    rings_.resize(ring_count);
    for (int i = 0; i < ring_count; ++i) {
        Ring& r = rings_[i];
        const float d = ring_count > 1 ? static_cast<float>(i) / (ring_count - 1) : 0.5f;
        r.radius = (0.16f + 0.84f * static_cast<float>(i + 1) / ring_count) *
                   radius_scale * kMaxOrbitRadius;
        // Varied speeds and directions; never exactly zero (no frozen rings).
        const float dir = (i % 2 == 0) ? 1.0f : -1.0f;
        r.angular_speed = dir * (0.18f + 0.55f * ring_hash(i, 1)) *
                          (1.0f + variation * (2.0f * ring_hash(i, 2) - 1.0f) * 0.9f);
        r.phase = ring_hash(i, 3) * kTau;
        r.spin = dir * (0.4f + 0.9f * ring_hash(i, 4));
        // Layered depth: outer/farther rings are smaller and dimmer.
        r.size = lerp_f(24.0f, 9.0f, d);
        r.alpha = lerp_f(0.95f, 0.40f, d);
        r.color_mix = ring_hash(i, 5);
        r.sides = 3 + ((i * 2 + 3) % 6);
        // Density (FR-007 analog): elements per ring, bounded.
        r.count = std::clamp(static_cast<int>(std::lround(
                                 (3.0f + 15.0f * params_.density) * (1.15f - 0.45f * d))),
                             2, kMaxPerRing);
    }
}

void GeometricOrbit::update(double dt) {
    time_ += dt * params_.speed;
    const float t = static_cast<float>(time_);

    // U8 m1: compute the element count FIRST and size the vector BEFORE any
    // write — operator[] past size() is UB even within capacity ([basic.life]).
    size_t total = 0;
    for (const Ring& r : rings_) total += static_cast<size_t>(r.count);
    elements_.resize(total);  // within reserved capacity: no allocation (NFR-003)

    size_t k = 0;
    for (size_t i = 0; i < rings_.size(); ++i) {
        const Ring& r = rings_[i];
        for (int j = 0; j < r.count; ++j) {
            const float angle = r.angular_speed * t + r.phase +
                                static_cast<float>(j) * kTau / r.count;
            Element& e = elements_[k++];
            e.position = Vector2{kCenterX + std::cos(angle) * r.radius,
                                 kCenterY + std::sin(angle) * r.radius};
            e.rotation = r.spin * t + r.phase;
            e.size = r.size;
            e.alpha = r.alpha;
            e.color_mix = r.color_mix;
            e.sides = r.sides;
        }
    }
}

void GeometricOrbit::draw(RenderTexture2D target) {
    const int w = target.texture.width;
    const int h = target.texture.height;
    if (w <= 0 || h <= 0) return;
    const float scale = std::min(static_cast<float>(w) / kSimWidth,
                                 static_cast<float>(h) / kSimHeight);
    // Centered for any aspect; radii use the uniform min-scale (no stretch).
    const Vector2 center_point{static_cast<float>(w) * 0.5f,
                               static_cast<float>(h) * 0.5f};
    const Color c1{to_255(params_.primary.r), to_255(params_.primary.g), to_255(params_.primary.b), 255};
    const Color c2{to_255(params_.secondary.r), to_255(params_.secondary.g), to_255(params_.secondary.b), 255};
    const float t = static_cast<float>(time_);

    BeginBlendMode(BLEND_ADDITIVE);

    // Faint orbit paths: reads as orbital mechanics, not decoration.
    for (const Ring& r : rings_) {
        const Color path{
            static_cast<unsigned char>(lerp_f(c1.r, c2.r, r.color_mix) * r.alpha * 0.10f),
            static_cast<unsigned char>(lerp_f(c1.g, c2.g, r.color_mix) * r.alpha * 0.10f),
            static_cast<unsigned char>(lerp_f(c1.b, c2.b, r.color_mix) * r.alpha * 0.10f),
            255};
        DrawPolyLines(center_point, 72, r.radius * scale, 0.0f, path);
    }

    // Pulsing core (periodic; focal point).
    const float core_r = (13.0f + 5.0f * std::sin(t * kTau / 6.0)) * scale;
    DrawCircleV(center_point, core_r * 2.2f,
                Color{c1.r, c1.g, c1.b, static_cast<unsigned char>(30)});
    DrawCircleV(center_point, core_r,
                Color{to_255(lerp_f(c1.r / 255.0f, 1.0f, 0.35f)),
                      to_255(lerp_f(c1.g / 255.0f, 1.0f, 0.35f)),
                      to_255(lerp_f(c1.b / 255.0f, 1.0f, 0.35f)), 200});

    // Orbiting elements: soft glow fill + restrained neon outline.
    for (const Element& e : elements_) {
        const Vector2 pos{e.position.x * scale, e.position.y * scale};
        const float m = e.color_mix;
        const Color col{to_255(lerp_f(c1.r / 255.0f, c2.r / 255.0f, m)),
                        to_255(lerp_f(c1.g / 255.0f, c2.g / 255.0f, m)),
                        to_255(lerp_f(c1.b / 255.0f, c2.b / 255.0f, m)), 255};
        DrawPoly(pos, e.sides, e.size * 1.7f * scale, e.rotation,
                 Color{col.r, col.g, col.b, to_255(e.alpha * 0.14f)});
        DrawPolyLines(pos, e.sides, e.size * scale, e.rotation,
                      Color{col.r, col.g, col.b, to_255(e.alpha)});
    }

    EndBlendMode();
}

}  // namespace luma::simulation