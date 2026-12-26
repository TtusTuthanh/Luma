#pragma once

#include <string>

#include "raylib.h"

namespace luma::rendering {

// RAII shader-pair wrapper with boundary error handling (Constitution VI,
// owned by T014). On load/compile failure raylib logs the GL compile log;
// this class adds the exact paths and reports !valid() so callers never
// render with a broken shader silently.
class ShaderAsset {
public:
    ShaderAsset() = default;
    ~ShaderAsset();

    ShaderAsset(const ShaderAsset&) = delete;
    ShaderAsset& operator=(const ShaderAsset&) = delete;

    ShaderAsset(ShaderAsset&& other) noexcept : shader_(other.shader_) {
        other.shader_ = Shader{};
    }
    ShaderAsset& operator=(ShaderAsset&& other) noexcept {
        if (this != &other) {
            unload();
            shader_ = other.shader_;
            other.shader_ = Shader{};
        }
        return *this;
    }

    // Loads vert/frag from the given paths; true when the program is valid.
    bool load(const std::string& vert_path, const std::string& frag_path);
    void unload();

    bool valid() const { return shader_.id > 0; }
    Shader& shader() { return shader_; }

private:
    Shader shader_{};
};

}  // namespace luma::rendering