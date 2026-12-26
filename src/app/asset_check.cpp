#include "app/asset_check.h"

#include <filesystem>

#ifndef LUMA_ASSETS_DIR
#define LUMA_ASSETS_DIR "assets"
#endif

namespace luma::app::assets {

std::string path_of(const char* rel_path) {
    return (std::filesystem::path(LUMA_ASSETS_DIR) / rel_path).string();
}

bool check_required_assets(std::string& first_missing) {
    first_missing.clear();
    const char* const required[] = {
        kFontRelPath, kRequiredShaderRelPaths[0], kRequiredShaderRelPaths[1]};
    for (const char* rel : required) {
        const std::string path = path_of(rel);
        std::error_code ec;
        if (!std::filesystem::is_regular_file(path, ec)) {
            first_missing = path;
            return false;
        }
    }
    return true;
}

}  // namespace luma::app::assets