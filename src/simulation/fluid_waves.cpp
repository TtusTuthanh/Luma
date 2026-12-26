#include "simulation/fluid_waves.h"

#include <cmath>
#include <string>

// Assets ship with the repo; the CMake define pins the source-tree path so
// the app runs from any working directory. Fallback keeps stray builds alive.
#ifndef LUMA_ASSETS_DIR
#define LUMA_ASSETS_DIR "assets"
#endif

namespace luma::simulation {

void FluidWaves::init() {
    time_ = 0.0;
    load_error_.clear();
    // Default raylib vertex shader (binding-safe for the 2D batch); custom
    // fragment only.
    const std::string frag = std::string(LUMA_ASSETS_DIR) + "/shaders/waves.frag";
    if (!shader_.load("", frag)) {
        // U8 F-1: surface to the user (app pushes a toast); keep bg-only fallback.
        load_error_ = "Fluid Waves shader failed to load - showing background only";
        return;  // raylib + ShaderAsset already logged the failure (Constitution VI)
    }
    Shader& s = shader_.shader();
    loc_time_ = GetShaderLocation(s, "u_time");
    loc_intensity_ = GetShaderLocation(s, "u_intensity");
    loc_layers_ = GetShaderLocation(s, "u_layers");
    loc_distortion_ = GetShaderLocation(s, "u_distortion");
    loc_primary_ = GetShaderLocation(s, "u_primary");
    loc_secondary_ = GetShaderLocation(s, "u_secondary");
    loc_background_ = GetShaderLocation(s, "u_background");
    loc_resolution_ = GetShaderLocation(s, "u_resolution");
    // U8 F-11: a missing uniform (-1) makes the program unusable; treat it
    // as a load failure so the app surfaces it and draw() skips rendering.
    if (loc_time_ < 0 || loc_intensity_ < 0 || loc_layers_ < 0 || loc_distortion_ < 0 ||
        loc_primary_ < 0 || loc_secondary_ < 0 || loc_background_ < 0 ||
        loc_resolution_ < 0) {
        load_error_ =
            "Fluid Waves shader is missing required uniforms - showing background only";
    }
}

void FluidWaves::set_parameters(const ModeParameters& params) {
    params_ = clamp_parameters(params, kModeIndex);
}

void FluidWaves::reset() { init(); }

void FluidWaves::update(double dt) {
    time_ += dt * params_.speed;
}

void FluidWaves::draw(RenderTexture2D target) {
    // A failed shader (or missing uniform) was surfaced at init(); never
    // render a broken program.
    if (load_error() != nullptr) return;
    const int w = target.texture.width;
    const int h = target.texture.height;
    if (w <= 0 || h <= 0) return;

    BeginShaderMode(shader_.shader());
    const float time_f = static_cast<float>(time_);
    SetShaderValue(shader_.shader(), loc_time_, &time_f, SHADER_UNIFORM_FLOAT);
    // Density is the mode-appropriate analog (FR-007): it scales band energy.
    const float intensity = static_cast<float>(params_.extras[0]) *
                            static_cast<float>(0.5 + std::clamp(params_.density, 0.0, 1.0));
    SetShaderValue(shader_.shader(), loc_intensity_, &intensity, SHADER_UNIFORM_FLOAT);
    const int layers = static_cast<int>(std::lround(params_.extras[1]));
    SetShaderValue(shader_.shader(), loc_layers_, &layers, SHADER_UNIFORM_INT);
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

    DrawRectangle(0, 0, w, h, WHITE);  // full-canvas quad; frag computes the color
    EndShaderMode();
}

}  // namespace luma::simulation