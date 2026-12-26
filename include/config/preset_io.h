#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "config/preset.h"

// JSON (de)serialization entry points (T029 implements; contract frozen by the
// scaffold, extended here with the T031 file-name/list helpers). `config` is
// the only module that includes nlohmann/json — the implementation .cpp does;
// this header stays JSON-free. Errors are returned as typed results, never
// exceptions across the boundary (T029).

namespace luma::config {

struct SaveResult {
    bool ok = false;
    std::string error;  // empty when ok; UI-surfaceable message
};

struct LoadResult {
    bool ok = false;
    std::string error;  // empty when ok
    Preset preset;      // valid only when ok
};

// Save `preset` as JSON to `path` (parent directories are created).
SaveResult save_preset(const std::string& path, const Preset& preset);

// Load + validate (structure, schema_version, mode range, parameter ranges,
// color validity) BEFORE returning (FR-012). State is untouched on failure;
// `app` applies only a valid Preset. Pure function: the caller's state cannot
// change whether the load succeeds or fails.
LoadResult load_preset(const std::string& path);

// Sanitize a user-provided preset name into a safe file-name stem (T031, no
// file dialogs per the F-04 decision): keeps [A-Za-z0-9-_], collapses runs of
// replacement characters, trims the edges. Path separators and dots can never
// survive, so traversal is impossible; the result may be empty when nothing
// usable remains (caller surfaces an error).
std::string sanitize_preset_name(std::string_view raw);

// File names (not paths) of the *.json presets in `dir`, sorted. A missing or
// unreadable directory yields an empty list — never throws (FR-013 boundary).
std::vector<std::string> list_presets(const std::string& dir);

// Directory policy (plan.md Storage): presets/ and exports/ are exe-relative
// and "overridable via config". `app` sets the base directory once at startup
// (GetApplicationDirectory); accessors compose the subdirectories. The static
// is set-once-then-read-only module configuration, not a service singleton.
void set_data_base_directory(const std::string& base);
std::string presets_directory();
std::string exports_directory();

}  // namespace luma::config