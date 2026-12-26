#pragma once

#include <cmath>
#include <cstdlib>

namespace luma::app {

// Parses the value of a hidden verification flag (--exit-after=<s>,
// --perf=<s>): fully consumed, finite, positive. Malformed input is rejected
// (U8 F-7: std::atof would silently yield 0 and drop the flag without a
// warning). Header-only so the zero-dep unit suite can test it directly.
inline bool parse_flag_seconds(const char* text, double& out) {
    char* end = nullptr;
    const double v = std::strtod(text, &end);
    if (end == text || *end != '\0' || !std::isfinite(v) || v <= 0.0) {
        return false;
    }
    out = v;
    return true;
}

}  // namespace luma::app