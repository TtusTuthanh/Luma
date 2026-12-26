#include "simulation/aurora.h"

#include <cmath>
#include <string>

#ifndef LUMA_ASSETS_DIR
#define LUMA_ASSETS_DIR "assets"
#endif

namespace luma::simulation {

void Aurora::init() {
    time_ = 0.0;
    load_error_.clear();
    // Default raylib vertex shader (binding-safe for the 2D batch); custom
    // fragment only.
    const std::string frag = std::string(LUMA_ASSETS_DIR) + "/shaders/aurora.frag";
    if (!shader_.load("", frag)) {
        // U8 F-1: surface to the user (app pushes a toast); keep bg-only fallback.
        load_error_ = "Aurora shader failed to load - showing background only";
        return;  // raylib + ShaderAsset already logged the failure (Constitution VI)
    }
    Shader& s = shader_.shader();
    loc_time_ = GetShaderLocation(s, "u_time");
    loc_curtains_ = GetShaderLocation(s, "u_curtains");
    loc_glow_ = GetShaderLocation(s, "u_glow");
    loc_distortion_ = GetShaderLocation(s, "u_distortion");
    loc_primary_ = GetShaderLocation(s, "u_primary");
    loc_secondary_ = GetShaderLocation(s, "u_secondary");
    loc_background_ = GetShaderLocation(s, "u_background");
    loc_resolution_ = GetShaderLocation(s, "u_resolution");
    // U8 F-11: a missing uniform (-1) makes the program unusable; treat it
    // as a load failure so the app surfaces it and draw() skips rendering.
    if (loc_time_ < 0 || loc_curtains_ < 0 || loc_glow_ < 0 || loc_distortion_ < 0 ||
        loc_primary_ < 0 || loc_secondary_ < 0 || loc_background_ < 0 ||
        loc_resolution_ < 0) {
        load_error_ = "Aurora shader is missing required uniforms - showing background only";
    }
}

void Aurora::set_parameters(const ModeParameters& params) {
    params_ = clamp_parameters(params, kModeIndex);
}

void Aurora::reset() { init(); }

void Aurora::update(double dt) {
    time_ += dt * params_.speed;
}

void Aurora::draw(RenderTexture2D target) {
    // Surfaced at init() (load error covers both compile failure and missing
    // uniforms); never render a broken program.
    if (load_error() != nullptr) return;
    const int w = target.texture.width;
    const int h = target.texture.height;
    if (w <= 0 || h <= 0) return;

    BeginShaderMode(shader_.shader());
    const float time_f = static_cast<float>(time_);
    SetShaderValue(shader_.shader(), loc_time_, &time_f, SHADER_UNIFORM_FLOAT);
    const int curtains = static_cast<int>(std::lround(params_.extras[0]));
    SetShaderValue(shader_.shader(), loc_curtains_, &curtains, SHADER_UNIFORM_INT);
    // Density is the mode-appropriate analog (FR-007): overall sky energy.
    const float glow = static_cast<float>(params_.extras[1]) *
                       static_cast<float>(0.5 + std::clamp(params_.density, 0.0, 1.0));
    SetShaderValue(shader_.shader(), loc_glow_, &glow, SHADER_UNIFORM_FLOAT);
    const float distortion = static_cast<float>(params_.extras[2]);
    SetShaderValue(shader_.shader(), loc_distortion_, &distortion, SHADER_UNIFORM_FLOAT);
    const float primary[3] = {params_.primary.r, params_.primary.g, params_.primary.b};
    SetShaderValue(shader_.shader(), loc_primary_, primary, SHADER_UNIFORM_VEC3);
    const float secondary[3] = {params_.secondary.r, params_.secondary.g, params_.secondary.b};
    SetShaderValue(shader_.shader(), loc_secondary_, secondary, SHADER_UNIFORM_VEC3);
    const float background[3] = {params_.background.r, params_.background.g, params_.background.b};
    SetShaderValue(shader_.shader(), loc_background_, background, SHADER_UNIFORM_VEC3);
    const int resolution[2] = {w, h};
    SetShaderValue(shader_.shader(), loc_resolution_, resolution, SHADER_UNIFORM_IVEC2);

    DrawRectangle(0, 0, w, h, WHITE);
    EndShaderMode();
}

}  // namespace luma::simulation