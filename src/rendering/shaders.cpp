#include "rendering/shaders.h"

namespace luma::rendering {

ShaderAsset::~ShaderAsset() { unload(); }

bool ShaderAsset::load(const std::string& vert_path, const std::string& frag_path) {
    unload();
    // Empty vert_path -> raylib's embedded default vertex shader. That is the
    // binding raylib's 2D batch VAO is built for (attribute locations are
    // baked at batch creation); custom vertex shaders can mismatch the baked
    // locations on VAO hardware, so fragment-only shaders use the default.
    const char* vert = vert_path.empty() ? nullptr : vert_path.c_str();
    shader_ = LoadShader(vert, frag_path.c_str());
    if (!IsShaderValid(shader_)) {
        // raylib already printed the GL compile/link log; name the paths so
        // the failure is actionable (Constitution VI: never fail silently).
        TraceLog(LOG_ERROR, "Luma: shader program failed to load: vert='%s' frag='%s'",
                 vert_path.c_str(), frag_path.c_str());
        shader_ = Shader{};
        return false;
    }
    return true;
}

void ShaderAsset::unload() {
    if (shader_.id > 0) {
        UnloadShader(shader_);
        shader_ = Shader{};
    }
}

}  // namespace luma::rendering