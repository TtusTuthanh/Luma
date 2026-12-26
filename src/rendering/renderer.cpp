#include "rendering/renderer.h"

namespace luma::rendering {

Renderer::~Renderer() {
    unload();
}

void Renderer::unload() {
    if (loaded_) {
        UnloadRenderTexture(texture_);
        texture_ = RenderTexture2D{};
        loaded_ = false;
    }
}

void Renderer::ensure_target(int width, int height) {
    if (width <= 0 || height <= 0) {
        return;  // minimized/invalid size: keep the previous target
    }
    if (loaded_ && texture_.texture.width == width && texture_.texture.height == height) {
        return;
    }
    // Load the replacement FIRST (U8 F-4): on allocation failure (GPU OOM)
    // keep the previous target instead of leaving the renderer with nothing.
    const RenderTexture2D next = LoadRenderTexture(width, height);
    if (next.id == 0) {
        TraceLog(LOG_ERROR,
                 "Luma: render texture allocation failed (%dx%d); keeping previous target",
                 width, height);
        return;
    }
    unload();
    texture_ = next;
    loaded_ = true;
}

void Renderer::begin_scene(Color background) {
    if (!loaded_) {
        return;
    }
    BeginTextureMode(texture_);
    ClearBackground(background);
}

void Renderer::end_scene() {
    if (!loaded_) {
        return;
    }
    EndTextureMode();
}

void Renderer::present(const Rectangle& dest) {
    if (!loaded_) {
        return;
    }
    // Render textures are Y-inverted; the negative source height flips the
    // image upright. The target is sized to `dest` by the app (canvas region),
    // so this mapping is exactly 1:1 — no stretching (NFR-002).
    const Rectangle source{0.0f, 0.0f, static_cast<float>(texture_.texture.width),
                           -static_cast<float>(texture_.texture.height)};
    DrawTexturePro(texture_.texture, source, dest, Vector2{0.0f, 0.0f}, 0.0f, WHITE);
}

bool Renderer::export_png(const std::string& path, std::string* error_out) const {
    // U8 F-6: every failure carries a reason so the caller's toast is
    // actionable (free disk? GL capture broken?) instead of generic.
    const auto fail = [error_out](const char* reason) {
        if (error_out != nullptr) *error_out = reason;
        return false;
    };
    if (!loaded_) {
        return fail("scene target not initialized");
    }
    Image image = LoadImageFromTexture(texture_.texture);
    if (image.data == nullptr) {
        return fail("GPU capture failed (empty image from render texture)");
    }
    ImageFlipVertical(&image);  // RTs are Y-inverted; export must be right-side up
    const bool ok = ExportImage(image, path.c_str());
    UnloadImage(image);
    if (ok) return true;
    return fail("file write failed (disk full or unwritable path)");
}

}  // namespace luma::rendering