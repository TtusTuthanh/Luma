#include "config/preset_io.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>

#include <nlohmann/json.hpp>

#include "raylib.h"  // TraceLog only: config's logging channel (U8 F-5)
#include "simulation/parameters.h"

// The ONLY place nlohmann/json may be included (Constitution II: config owns
// JSON). No exception crosses the module boundary: everything is caught and
// returned as typed SaveResult/LoadResult (T029, FR-012/FR-013).

namespace luma::config {
namespace {

namespace fs = std::filesystem;
using nlohmann::json;
using simulation::kGlobalParamRanges;
using simulation::kModeExtraCount;
using simulation::kModeParamRanges;

// Directory policy storage (see preset_io.h): set once by app at startup.
std::string& data_base() {
    static std::string base;  // set-once-then-read-only module configuration
    return base;
}

bool is_number(const json& j) { return j.is_number(); }

// Validates one global parameter (speed/density): present, numeric, finite,
// inside its declared range. Writes a distinct error per failure kind.
bool read_global_param(const json& params, const char* key, double& out,
                       std::string& err) {
    if (!params.contains(key)) {
        err = std::string("missing '") + key + "'";
        return false;
    }
    if (!is_number(params[key])) {
        err = std::string("'") + key + "' must be a number";
        return false;
    }
    const double v = params[key].get<double>();
    if (!std::isfinite(v)) {
        err = std::string("'") + key + "' must be finite";
        return false;
    }
    const simulation::ParamRange& range =
        std::strcmp(key, "speed") == 0 ? kGlobalParamRanges[0] : kGlobalParamRanges[1];
    if (v < range.min || v > range.max) {
        err = std::string("'") + key + "' out of range [" + std::to_string(range.min) +
              ", " + std::to_string(range.max) + "]";
        return false;
    }
    out = v;
    return true;
}

bool read_color(const json& colors, const char* key, RgbColor& out, std::string& err) {
    if (!colors.contains(key)) {
        err = std::string("missing color '") + key + "'";
        return false;
    }
    const json& c = colors[key];
    if (!c.is_array() || c.size() != 3) {
        err = std::string("color '") + key + "' must be an array of 3 numbers";
        return false;
    }
    for (int i = 0; i < 3; ++i) {
        if (!is_number(c[i])) {
            err = std::string("color '") + key + "' must be an array of 3 numbers";
            return false;
        }
        const double v = c[i].get<double>();
        if (!std::isfinite(v) || v < 0.0 || v > 1.0) {
            err = std::string("color '") + key + "' channel " + std::to_string(i) +
                  " out of range [0, 1]";
            return false;
        }
        out.rgb[i] = static_cast<float>(v);
    }
    return true;
}

}  // namespace

void set_data_base_directory(const std::string& base) { data_base() = base; }

std::string presets_directory() {
    return (fs::path(data_base()) / "presets").string();
}

std::string exports_directory() {
    return (fs::path(data_base()) / "exports").string();
}

SaveResult save_preset(const std::string& path, const Preset& preset) {
    try {
        const fs::path p{path};
        std::error_code ec;
        if (p.has_parent_path()) {
            fs::create_directories(p.parent_path(), ec);
            if (ec) return {false, "cannot create directory: " + ec.message()};
        }
        json j;
        j["schema_version"] = preset.schema_version;
        j["mode"] = preset.mode_id;
        j["parameters"] = {{"speed", preset.speed},
                           {"density", preset.density},
                           {"extras", json::array()}};
        for (const double e : preset.extras) {
            j["parameters"]["extras"].push_back(e);
        }
        const auto color_json = [](const RgbColor& c) {
            return json{static_cast<double>(c.rgb[0]), static_cast<double>(c.rgb[1]),
                        static_cast<double>(c.rgb[2])};
        };
        j["colors"] = {{"primary", color_json(preset.primary)},
                       {"secondary", color_json(preset.secondary)},
                       {"background", color_json(preset.background)}};

        std::ofstream out(p, std::ios::binary | std::ios::trunc);
        if (!out) return {false, "cannot open file for writing: " + path};
        out << j.dump(2) << "\n";
        out.close();
        if (!out) return {false, "write failed: " + path};
        return {true, {}};
    } catch (const std::exception& e) {
        return {false, std::string("save failed: ") + e.what()};
    }
}

LoadResult load_preset(const std::string& path) {
    Preset out{};
    try {
        std::ifstream in(path, std::ios::binary);
        if (!in) return {false, "cannot open file: " + path, Preset{}};

        json j;
        try {
            in >> j;
        } catch (const json::parse_error& e) {
            return {false, std::string("malformed JSON: ") + e.what(), Preset{}};
        }
        if (!j.is_object()) return {false, "preset must be a JSON object", Preset{}};

        // schema_version: present, integer, exact match (FR-012; constitution
        // "unknown/missing version ... is a clear, user-visible error").
        if (!j.contains("schema_version") || !j["schema_version"].is_number_integer()) {
            return {false, "missing or invalid 'schema_version'", Preset{}};
        }
        const int version = j["schema_version"].get<int>();
        if (version != preset_schema_version) {
            return {false,
                    "unsupported schema_version " + std::to_string(version) +
                        " (expected " + std::to_string(preset_schema_version) + ")",
                    Preset{}};
        }

        // mode: present, integer, inside the registry range.
        if (!j.contains("mode") || !j["mode"].is_number_integer()) {
            return {false, "missing or invalid 'mode'", Preset{}};
        }
        const int mode = j["mode"].get<int>();
        if (mode < preset_mode_id_min || mode > preset_mode_id_max) {
            return {false,
                    "mode " + std::to_string(mode) + " out of range [" +
                        std::to_string(preset_mode_id_min) + ", " +
                        std::to_string(preset_mode_id_max) + "]",
                    Preset{}};
        }

        // parameters: speed/density/extras, each inside its declared range.
        if (!j.contains("parameters") || !j["parameters"].is_object()) {
            return {false, "missing 'parameters' object", Preset{}};
        }
        const json& params = j["parameters"];
        std::string err;
        if (!read_global_param(params, "speed", out.speed, err)) {
            return {false, err, Preset{}};
        }
        if (!read_global_param(params, "density", out.density, err)) {
            return {false, err, Preset{}};
        }
        if (!params.contains("extras") || !params["extras"].is_array() ||
            params["extras"].size() != kModeExtraCount) {
            return {false, "'extras' must be an array of " +
                               std::to_string(kModeExtraCount) + " numbers",
                    Preset{}};
        }
        for (int i = 0; i < kModeExtraCount; ++i) {
            if (!is_number(params["extras"][i])) {
                return {false, "'extras' must be an array of " +
                                   std::to_string(kModeExtraCount) + " numbers",
                        Preset{}};
            }
            const double v = params["extras"][i].get<double>();
            const simulation::ParamRange& range = kModeParamRanges[mode][i];
            if (!std::isfinite(v) || v < range.min || v > range.max) {
                return {false,
                        std::string("extra '") + range.name + "' out of range [" +
                            std::to_string(range.min) + ", " + std::to_string(range.max) +
                            "]",
                        Preset{}};
            }
            out.extras[i] = v;
        }

        // colors: primary/secondary/background, each [r,g,b] in [0,1].
        if (!j.contains("colors") || !j["colors"].is_object()) {
            return {false, "missing 'colors' object", Preset{}};
        }
        const json& colors = j["colors"];
        if (!read_color(colors, "primary", out.primary, err)) {
            return {false, err, Preset{}};
        }
        if (!read_color(colors, "secondary", out.secondary, err)) {
            return {false, err, Preset{}};
        }
        if (!read_color(colors, "background", out.background, err)) {
            return {false, err, Preset{}};
        }

        out.schema_version = preset_schema_version;
        out.mode_id = mode;
        return {true, {}, out};
    } catch (const std::exception& e) {
        return {false, std::string("invalid preset: ") + e.what(), Preset{}};
    }
}

std::string sanitize_preset_name(std::string_view raw) {
    std::string out;
    out.reserve(raw.size() < 48 ? raw.size() : 48);
    // A leading disallowed char is skipped (no dash substitution); a literal
    // leading '-' is allowed and kept (U8 m3: comment was inaccurate).
    bool prev_dash = true;
    for (const char ch : raw) {
        const bool allowed =
            (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
            (ch >= '0' && ch <= '9') || ch == '-' || ch == '_';
        if (!allowed) {
            if (!prev_dash && out.size() < 48) out.push_back('-');
            prev_dash = true;
            continue;
        }
        if (out.size() >= 48) break;
        out.push_back(ch);
        prev_dash = false;
    }
    // '.' is not in the allowed set above and can never be pushed; trimming
    // it was dead (U8 m3).
    while (!out.empty() && (out.back() == '-' || out.back() == '_')) {
        out.pop_back();
    }
    return out;
}

std::vector<std::string> list_presets(const std::string& dir) {
    std::vector<std::string> names;
    std::error_code ec;
    if (!fs::is_directory(dir, ec)) return names;  // missing dir -> empty (documented, benign)
    try {
        for (const auto& entry : fs::directory_iterator(dir)) {
            if (!entry.is_regular_file()) continue;
            if (entry.path().extension() != ".json") continue;
            names.push_back(entry.path().filename().string());
        }
    } catch (const fs::filesystem_error& e) {
        // U8 F-5: surface a failed/truncated scan instead of returning a
        // silently partial list; whatever was collected is still returned.
        TraceLog(LOG_WARNING, "Luma: preset directory scan incomplete: %s", e.what());
    }
    std::sort(names.begin(), names.end());
    return names;
}

}  // namespace luma::config