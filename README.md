# Luma — Generative Art Studio

A minimalist native generative art studio: four animated modes render living artwork on a dominant canvas; a small dark UI shapes each piece; results are captured as PNG and recalled as JSON presets. C++20, raylib, no framework.

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-blue.svg)](CMakeLists.txt)
[![raylib 5.5](https://img.shields.io/badge/raylib-5.5-blue.svg)](https://github.com/raysan5/raylib)

## Overview

Luma is a standalone desktop generative-art application with no external framework dependency. It ships four animated modes:

| Mode | Description |
|------|-------------|
| **Particle Field** | CPU particle pool driven by a flow field |
| **Fluid Waves** | Fragment shader, seamless 12 s loop |
| **Aurora** | Fragment shader curtains |
| **Geometric Orbit** | CPU rings |

Each mode is a self-contained state + draw unit: `update(dt)` mutates only its own state; `draw()` renders into a target provided by the rendering layer. All animation is delta-time based.

## Prerequisites

| Tool | Version | Notes |
|------|---------|-------|
| CMake | ≥ 3.24 | FetchContent pins both deps |
| Ninja | any recent | — |
| GCC (MSYS2 UCRT64) | 16.2.0 | `pacman -S mingw-w64-ucrt-x86_64-gcc` |
| Git | any recent | FetchContent clones over HTTPS — network required on first configure |

Run from an **MSYS2 UCRT64 shell** (or a shell with UCRT64 `bin` on PATH) so `g++`, libgcc, and the UCRT runtime are found.

No other dependencies: raylib `5.5` and nlohmann/json `v3.12.0` are fetched and pinned by CMake.

## Build & Run

From the repo root:

```powershell
# Windows PowerShell (MSYS2 UCRT64 environment)
cmake -B build -G Ninja
cmake --build build
.\build\luma.exe
```

One-liner for any OS with the same toolchain:

```bash
cmake -B build -G Ninja && cmake --build build && ./build/luma
```

The app opens a 1280×720 resizable window. `ESC` or closing the window quits cleanly. Hidden verification flags (not UI): `--exit-after=<seconds>`, `--selftest-actions`, `--perf[=<seconds-per-mode>]`.

## Directory Structure

```
Luma/
├── LICENSE
├── README.md
├── CMakeLists.txt
├── .gitignore
├── assets/          # shaders + bundled Barlow-Regular.ttf
├── include/         # public headers
├── src/             # app, rendering, simulation, ui, config modules
├── presets/         # created on demand (JSON presets)
└── exports/         # created on demand (PNG exports)
```

## Storage

All paths are exe-relative (no file dialogs by design):

- **Presets** — `presets/` next to the executable. Saved with a user-provided name (sanitized: `[A-Za-z0-9-_]` only); load from the sorted list in the panel. Invalid presets are rejected with a UI toast and leave the current state untouched.
- **PNG exports** — `exports/` next to the executable, named `luma_<mode>_<timestamp>.png` (scene only — no UI — right-side up).
- Both directories are created on demand; failures surface as UI toasts with the attempted path.

## Tests

```powershell
ctest --test-dir build --output-on-failure
```

Registered tests: `luma_tests_unit` (zero-dependency assert suite), `luma_smoke_modes` (integration smoke across all four modes), and `luma_smoke_selftest` (U5 logic table).

## License

[MIT](LICENSE).

## Font License

`assets/fonts/Barlow-Regular.ttf` — [Barlow](https://github.com/jpt/barlow) by the Barlow Project Authors, licensed under the [SIL Open Font License 1.1](assets/fonts/OFL.txt) (bundled copy). This is the only font: the UI never falls back to a default/system font.

raylib (zlib/libpng) and nlohmann/json (MIT) are fetched dependencies, not bundled assets.