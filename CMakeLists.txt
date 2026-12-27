cmake_minimum_required(VERSION 3.24)
project(Luma VERSION 0.1.0 LANGUAGES C CXX)

# Constitution I: C++20 only, pinned deps via FetchContent, -Wall -Wextra.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# T006: formal test suite (tests/) registered with CTest.
enable_testing()

# NFR-008 gate: build the test suite with UndefinedBehaviorSanitizer
# (cmake -B build-ubsan -DLUMA_UBSAN=ON). ASan availability on this toolchain
# is probed separately (T006); see results/u6-report.md for the recorded
# probe and the fallback applied when ASan is unavailable.
option(LUMA_UBSAN "Build the test suite with -fsanitize=undefined (NFR-008)" OFF)

include(FetchContent)

# raylib — upstream tag carries NO 'v' prefix (Constitution I).
FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5
    GIT_SHALLOW TRUE
)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
set(PLATFORM_DESKTOP ON CACHE BOOL "" FORCE)
set(PLATFORM_DRM OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(raylib)

# nlohmann/json — v3.12.0 is the first CMake 4.x-compatible release;
# v3.11.3 must NOT be used (Constitution I).
FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.12.0
    GIT_SHALLOW TRUE
)
set(JSON_BuildTests OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(nlohmann_json)

# Assets ship with the repo; pin the source-tree path so binaries run from any
# working directory (smoke harness included).
set(LUMA_ASSETS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/assets")

# Simulation + shader helper sources shared by the app and the smoke harness.
set(LUMA_ENGINE_SOURCES
    src/rendering/shaders.cpp
    src/simulation/particle_field.cpp
    src/simulation/fluid_waves.cpp
    src/simulation/aurora.cpp
    src/simulation/geometric_orbit.cpp
)

# Persistence (config) sources: shared by the app and the smoke harness's
# --selftest mode (preset round-trip / validation / randomize checks).
set(LUMA_CONFIG_SOURCES
    src/config/preset_io.cpp
    src/config/randomize.cpp
)

# UI module sources (app-only; the harness uses the raylib-free ui/layout.h).
set(LUMA_UI_SOURCES
    src/ui/ui.cpp
    src/ui/toolbar.cpp
    src/ui/panel.cpp
    src/ui/widgets.cpp
    src/ui/messages.cpp
)

add_executable(luma
    src/main.cpp
    src/app/app.cpp
    src/app/asset_check.cpp
    src/app/mode_factory.cpp
    src/rendering/renderer.cpp
    ${LUMA_ENGINE_SOURCES}
    ${LUMA_CONFIG_SOURCES}
    ${LUMA_UI_SOURCES}
)

target_include_directories(luma PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(luma PRIVATE raylib nlohmann_json::nlohmann_json)
target_compile_options(luma PRIVATE -Wall -Wextra)
target_compile_definitions(luma PRIVATE LUMA_ASSETS_DIR="${LUMA_ASSETS_DIR}")

# Non-visual per-mode verification harness (U4) + U5 --selftest mode
# (headless-logic checks: layout math, randomize, presets, PNG export).
# Kept out of tests/CMakeLists.txt on purpose: T006 formalizes the unit-test
# target; this one stays separate.
# Guard: tests/ has not been committed yet, so smoke_main.cpp is missing in a
# fresh checkout; skip the smoke target until the tests/ directory lands.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/smoke_main.cpp")
add_executable(luma_smoke
    tests/smoke_main.cpp
    src/app/mode_factory.cpp
    src/rendering/renderer.cpp
    ${LUMA_ENGINE_SOURCES}
    ${LUMA_CONFIG_SOURCES}
)

target_include_directories(luma_smoke PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(luma_smoke PRIVATE raylib nlohmann_json::nlohmann_json)
target_compile_options(luma_smoke PRIVATE -Wall -Wextra)
target_compile_definitions(luma_smoke PRIVATE LUMA_ASSETS_DIR="${LUMA_ASSETS_DIR}")
endif()

# Zero-dependency test binary hook (T006): tests/CMakeLists.txt lands with the
# assertion-macro runner; this hook picks it up automatically once it exists.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/CMakeLists.txt")
    add_subdirectory(tests)
endif()