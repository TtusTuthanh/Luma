#pragma once

#include "raylib.h"  // RenderTexture2D: modes render into rendering-layer targets
#include "simulation/parameters.h"

// Frozen generative-mode contract (T009; Constitution v1.0.1 §II): a mode is
// a self-contained state+draw unit. update(dt) mutates only its own state;
// draw renders into a target PROVIDED BY the rendering layer. Adding a mode
// must not require editing another mode's code.

namespace luma::simulation {

// Virtual simulation space: modes compute in these units and scale to the
// render target at draw time, so artwork is resolution-independent (NFR-002).
// 16:9 to match the default window. bounds() reports this domain.
inline constexpr int kSimWidth = 1600;
inline constexpr int kSimHeight = 900;
inline constexpr Rectangle kSimBounds{0.0f, 0.0f,
                                      static_cast<float>(kSimWidth),
                                      static_cast<float>(kSimHeight)};

// ModeParameters/ModeColor/ParamRange live in simulation/parameters.h
// (raylib-free; T012 single source of truth) and are re-exported here.
class Mode {
public:
    virtual ~Mode() = default;  // C.35: polymorphic base, public virtual dtor
    // C.67: polymorphic base — suppress copy/move. Concrete modes are final
    // and owned via unique_ptr; nothing ever copies or moves one. Declaring
    // the default ctor explicitly: user-declared copy/move suppresses the
    // implicit one, which derived classes' make_unique relies on.
    Mode() = default;
    Mode(const Mode&) = delete;
    Mode& operator=(const Mode&) = delete;
    Mode(Mode&&) = delete;
    Mode& operator=(Mode&&) = delete;

    virtual const char* name() const = 0;
    virtual void init() = 0;                               // (re)initialize own state
    virtual void set_parameters(const ModeParameters& params) = 0;
    virtual const ModeParameters& parameters() const = 0;  // params access
    virtual void update(double dt) = 0;                    // delta-time state advance
    virtual void draw(RenderTexture2D target) = 0;         // draws into rendering-layer target
    virtual void reset() = 0;                              // restore initial state
    // Additive (U4, T012/T013 support): the simulation domain this mode
    // occupies; verification asserts elements stay inside it.
    virtual Rectangle bounds() const = 0;

    // Load-error channel (U8 F-1): non-null when init() hit a resource load
    // failure (e.g. shader compile/uniform missing). The app surfaces it as
    // an error toast (FR-013); the mode keeps its graceful bg-only fallback.
    virtual const char* load_error() const { return nullptr; }
};

}  // namespace luma::simulation