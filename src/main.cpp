#include <cstdio>
#include <string>
#include <string_view>

#include "app/app.h"
#include "app/asset_check.h"
#include "app/flag_parse.h"

int main(int argc, char** argv) {
    // Hidden verification flags:
    //   --exit-after=<seconds> (U4): clean close after the given wall time.
    //   --selftest-actions (U5): exercise every wired UI action once through
    //   the real callback path, then close (see App::run).
    //   --perf[=<seconds-per-mode>] (U6): measure sustained per-mode frame
    //   times at 1920x1080 (T018/T038 gate), print the table, then close.
    //   Default measurement window: 10 s per mode.
    double auto_close_after = -1.0;
    bool selftest_actions = false;
    double perf_seconds = -1.0;
    constexpr std::string_view exit_prefix = "--exit-after=";
    constexpr std::string_view perf_prefix = "--perf=";
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        // U8 F-7: malformed values are rejected loudly (exit 2) instead of
        // being silently dropped by atof's 0.0 fallback.
        if (arg.starts_with(exit_prefix)) {
            const char* value = arg.c_str() + exit_prefix.size();
            if (!luma::app::parse_flag_seconds(value, auto_close_after)) {
                std::fprintf(stderr, "Luma: malformed --exit-after value: '%s' "
                                     "(expected a positive number of seconds)\n",
                             value);
                return 2;
            }
        } else if (arg == "--selftest-actions") {
            selftest_actions = true;
        } else if (arg.starts_with(perf_prefix)) {
            const char* value = arg.c_str() + perf_prefix.size();
            if (!luma::app::parse_flag_seconds(value, perf_seconds)) {
                std::fprintf(stderr, "Luma: malformed --perf value: '%s' "
                                     "(expected a positive number of seconds)\n",
                             value);
                return 2;
            }
        } else if (arg == "--perf") {
            perf_seconds = 10.0;
        }
    }

    // T002 startup asset gate: fail loudly BEFORE any window exists (spec:
    // "the app does not start in a broken visual state").
    std::string missing;
    if (!luma::app::assets::check_required_assets(missing)) {
        std::fprintf(stderr, "Luma: required asset missing: %s\n", missing.c_str());
        return 1;
    }

    luma::app::App app;
    return app.run(auto_close_after, selftest_actions, perf_seconds);
}