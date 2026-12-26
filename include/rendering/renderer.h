#pragma once

#include <string>

#include "raylib.h"

namespace luma::rendering {

// Frozen rendering contract (T004 owns the full workflow; T021+ added the
// canvas region; T033 added export). The renderer owns the scene
// RenderTexture2D: modes draw into it, UI is drawn over it for display, and
// the texture is presented into the canvas rect. Export (T033) captures
// target() without UI.
class Renderer {
public:
    Renderer() = default;
    ~Renderer();  // unloads the render texture (R.1)

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    // (Re)create the scene target at the given size; no-op when unchanged.
    // Call every frame with the CANVAS size (NFR-002: no stretching).
    void ensure_target(int width, int height);

    // Begin drawing the scene into the target, cleared to `background`.
    void begin_scene(Color background);
    void end_scene();

    // Present the scene target into `dest` (the canvas rect from the UI
    // layout; Y-corrected). The target is sized to `dest`, so the mapping is
    // 1:1 — the renderer never introduces distortion (NFR-002).
    void present(const Rectangle& dest);

    // Capture the completed scene (UI excluded — it was never drawn into the
    // target) to `path` as PNG (T033, FR-010). Verified raylib 5.5 chain:
    // LoadImageFromTexture -> empty-image check -> ImageFlipVertical (RTs are
    // Y-inverted) -> ExportImage (bool checked) -> UnloadImage. Returns false
    // on any failure; `error_out` (optional) receives the reason (U8 F-6:
    // GL capture vs file write) so the caller can surface an actionable
    // toast (FR-013). Must be called with the scene pass complete
    // (end_scene() already ran).
    bool export_png(const std::string& path, std::string* error_out = nullptr) const;

    // Scene target for mode drawing (T013+) and export capture (T033).
    RenderTexture2D target() const { return texture_; }

    void unload();

private:
    RenderTexture2D texture_{};  // zero-init; `loaded_` tracks validity
    bool loaded_ = false;
};

}  // namespace luma::rendering