#include "simulation/particle_field.h"

#include <algorithm>
#include <cmath>
#include <random>

namespace luma::simulation {
namespace {

// Deterministic integer hash -> [0,1): sin-free, allocation-free, stable
// across runs (verification depends on it).
float hash21(int x, int y) {
    unsigned int h = static_cast<unsigned int>(x) * 1973u +
                     static_cast<unsigned int>(y) * 9277u + 26699u;
    h ^= h >> 13;
    h *= 1274126177u;
    h ^= h >> 16;
    return static_cast<float>(h) * (1.0f / 4294967296.0f);
}

float smooth_fade(float t) { return t * t * (3.0f - 2.0f * t); }

float value_noise(float x, float y) {
    const int ix = static_cast<int>(std::floor(x));
    const int iy = static_cast<int>(std::floor(y));
    const float fx = x - static_cast<float>(ix);
    const float fy = y - static_cast<float>(iy);
    const float ux = smooth_fade(fx);
    const float uy = smooth_fade(fy);
    const float a = hash21(ix, iy);
    const float b = hash21(ix + 1, iy);
    const float c = hash21(ix, iy + 1);
    const float d = hash21(ix + 1, iy + 1);
    const float ab = a + (b - a) * ux;
    const float cd = c + (d - c) * ux;
    return ab + (cd - ab) * uy;
}

// Two octaves: enough structure for organic flow, cheap per particle.
float fbm2(float x, float y) {
    return 0.65f * value_noise(x, y) +
           0.35f * value_noise(x * 2.13f + 31.7f, y * 2.13f + 11.3f);
}

unsigned char to_255(float v) {
    return static_cast<unsigned char>(std::clamp(v, 0.0f, 1.0f) * 255.0f + 0.5f);
}

float lerp_f(float a, float b, float t) { return a + (b - a) * t; }

constexpr float kTau = 6.28318530718f;
constexpr float kMaxSpeed = 260.0f;  // px/s: keeps per-step displacement far below the pool size

}  // namespace

void ParticleField::init() {
    if (trail_.id != 0) {
        UnloadRenderTexture(trail_);
        trail_ = RenderTexture2D{};
        trail_width_ = trail_height_ = 0;
    }
    particles_.clear();
    particles_.reserve(kMaxParticles);  // once; update() never allocates (NFR-003)

    std::mt19937 rng(20261226u);  // fixed seed: reproducible verification runs
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);
    for (int i = 0; i < kMaxParticles; ++i) {
        Particle p;
        p.position = Vector2{unit(rng) * kSimWidth, unit(rng) * kSimHeight};
        p.velocity = Vector2{(unit(rng) - 0.5f) * 60.0f, (unit(rng) - 0.5f) * 60.0f};
        p.phase = unit(rng) * kTau;
        p.color_mix = unit(rng);
        particles_.push_back(p);
    }
    time_ = 0.0;
    last_dt_ = 1.0 / 60.0;
    center_of_mass_ = Vector2{kSimWidth * 0.5f, kSimHeight * 0.5f};
    active_count_ = std::clamp(
        static_cast<int>(std::lround(kMinParticles +
                                     (kMaxParticles - kMinParticles) * params_.density)),
        kMinParticles, kMaxParticles);
}

void ParticleField::set_parameters(const ModeParameters& params) {
    params_ = clamp_parameters(params, kModeIndex);
    active_count_ = std::clamp(
        static_cast<int>(std::lround(kMinParticles +
                                     (kMaxParticles - kMinParticles) * params_.density)),
        kMinParticles, kMaxParticles);
}

void ParticleField::reset() { init(); }

void ParticleField::update(double dt) {
    time_ += dt * params_.speed;
    const int n = active_count_;
    if (n <= 0) return;

    // Center of mass: the cheap global "mutual attraction" (FR-002 allows a
    // center-of-mass approximation instead of O(n^2) pairwise forces).
    float cx = 0.0f;
    float cy = 0.0f;
    for (int i = 0; i < n; ++i) {
        cx += particles_[i].position.x;
        cy += particles_[i].position.y;
    }
    center_of_mass_ = Vector2{cx / n, cy / n};

    const float turbulence = static_cast<float>(params_.extras[2]);
    const float attraction = static_cast<float>(params_.extras[0]);
    // Base flow keeps the field alive even at turbulence 0 (no frozen smear).
    const float flow = 40.0f + 90.0f * turbulence;
    const float noise_scale = 0.0016f;
    const float drift = static_cast<float>(time_) * 0.03f;  // field evolves with dt
    const float damp = std::exp(-1.1f * static_cast<float>(dt));  // frame-rate independent drag

    for (int i = 0; i < n; ++i) {
        Particle& p = particles_[i];

        // Flow-field angle from fbm; phase offsets break lattice alignment.
        const float nv = fbm2(p.position.x * noise_scale + drift,
                              p.position.y * noise_scale - drift * 0.7f + p.phase * 0.05f);
        const float angle = nv * kTau * 2.0f;
        float ax = std::cos(angle) * flow;
        float ay = std::sin(angle) * flow;

        // Attraction to the center of mass + a slight tangential swirl:
        // cohesive drift instead of radial collapse.
        const float dx = center_of_mass_.x - p.position.x;
        const float dy = center_of_mass_.y - p.position.y;
        ax += dx * 0.020f * attraction - dy * 0.006f * attraction;
        ay += dy * 0.020f * attraction + dx * 0.006f * attraction;

        // Delta-time integration (NFR-001).
        p.velocity.x = (p.velocity.x + ax * static_cast<float>(dt)) * damp;
        p.velocity.y = (p.velocity.y + ay * static_cast<float>(dt)) * damp;
        const float sp2 = p.velocity.x * p.velocity.x + p.velocity.y * p.velocity.y;
        if (sp2 > kMaxSpeed * kMaxSpeed) {
            const float s = kMaxSpeed / std::sqrt(sp2);
            p.velocity.x *= s;
            p.velocity.y *= s;
        }
        p.position.x += p.velocity.x * static_cast<float>(dt);
        p.position.y += p.velocity.y * static_cast<float>(dt);

        // Toroidal wrap: particles reappear on the opposite edge — organic,
        // no edge pile-up, and always inside bounds() (verified).
        if (p.position.x < 0.0f) p.position.x += kSimWidth;
        else if (p.position.x >= kSimWidth) p.position.x -= kSimWidth;
        if (p.position.y < 0.0f) p.position.y += kSimHeight;
        else if (p.position.y >= kSimHeight) p.position.y -= kSimHeight;

        // Smooth primary<->secondary color transition (FR-002).
        p.color_mix = 0.5f + 0.5f * std::sin(p.phase * 7.0f + static_cast<float>(time_) * 0.5f);
    }
    last_dt_ = dt;
}

void ParticleField::ensure_trail_target(int width, int height) {
    if (trail_.id != 0 && trail_width_ == width && trail_height_ == height) return;
    // Load the replacement FIRST (U8 F-4): on allocation failure (GPU OOM)
    // keep the previous trail instead of leaving an invalid target bound.
    const RenderTexture2D next = LoadRenderTexture(width, height);
    if (next.id == 0) {
        TraceLog(LOG_ERROR, "Luma: trail render texture allocation failed (%dx%d)",
                 width, height);
        return;  // draw() skips the frame until an allocation succeeds
    }
    if (trail_.id != 0) {
        UnloadRenderTexture(trail_);
    }
    trail_ = next;
    trail_width_ = width;
    trail_height_ = height;
    BeginTextureMode(trail_);
    // Opaque start: alpha-blended fades square the source alpha, so a
    // transparent trail would converge below 1.0 and the composite would
    // leave the scene slightly translucent (measured 248/255 in U4 smoke).
    ClearBackground(Color{to_255(params_.background.r), to_255(params_.background.g),
                          to_255(params_.background.b), 255});
    EndTextureMode();
}

void ParticleField::draw(RenderTexture2D target) {
    const int w = target.texture.width;
    const int h = target.texture.height;
    if (w <= 0 || h <= 0) return;
    ensure_trail_target(w, h);
    if (trail_.id == 0) return;  // allocation failed (logged): bg-only frame (U8 F-4)

    // Trail persistence -> per-frame fade alpha, dt-aware (NFR-001):
    // persistence^60 is the retained fraction per second.
    const float fade = 1.0f - std::pow(static_cast<float>(params_.extras[1]),
                                       static_cast<float>(last_dt_ * 60.0));

    BeginTextureMode(trail_);
    const Color bg{to_255(params_.background.r), to_255(params_.background.g),
                   to_255(params_.background.b), to_255(fade)};
    DrawRectangle(0, 0, w, h, bg);  // fade old trails toward the background

    BeginBlendMode(BLEND_ADDITIVE);
    const float sx = static_cast<float>(w) / kSimWidth;
    const float sy = static_cast<float>(h) / kSimHeight;
    const float scale = std::min(sx, sy);
    const Color c1{to_255(params_.primary.r), to_255(params_.primary.g), to_255(params_.primary.b), 255};
    const Color c2{to_255(params_.secondary.r), to_255(params_.secondary.g), to_255(params_.secondary.b), 255};
    for (int i = 0; i < active_count_; ++i) {
        const Particle& p = particles_[i];
        const float speed_norm = std::min(1.0f,
            std::sqrt(p.velocity.x * p.velocity.x + p.velocity.y * p.velocity.y) / kMaxSpeed);
        const float m = p.color_mix;
        const float bright = 0.40f + 0.60f * speed_norm;
        const Color col{
            to_255(lerp_f(c1.r / 255.0f, c2.r / 255.0f, m) * bright),
            to_255(lerp_f(c1.g / 255.0f, c2.g / 255.0f, m) * bright),
            to_255(lerp_f(c1.b / 255.0f, c2.b / 255.0f, m) * bright),
            to_255(bright)};
        const float size = std::max(1.0f, (1.6f + 2.6f * speed_norm) * scale * 1.5f);
        const float px = p.position.x * sx;
        const float py = p.position.y * sy;
        DrawRectangle(static_cast<int>(px - size * 0.5f), static_cast<int>(py - size * 0.5f),
                      static_cast<int>(size), static_cast<int>(size), col);
    }
    EndBlendMode();
    EndTextureMode();
    // NOTE: raylib's EndTextureMode is NOT stack-based — it binds the SCREEN
    // framebuffer (rcore.c). Rebind the caller-provided scene target and
    // composite the trail into it; leave the target active so the caller's
    // end_scene()/EndTextureMode() ends this pass correctly.
    BeginTextureMode(target);

    // RTs are Y-inverted: negative source height flips upright (same chain
    // as Renderer::present). Source uses the trail's OWN size: identical to
    // (w,h) on the happy path, correct if a stale trail survived an OOM.
    const Rectangle source{0.0f, 0.0f, static_cast<float>(trail_.texture.width),
                           -static_cast<float>(trail_.texture.height)};
    const Rectangle dest{0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h)};
    DrawTexturePro(trail_.texture, source, dest, Vector2{0.0f, 0.0f}, 0.0f, WHITE);
}

}  // namespace luma::simulation