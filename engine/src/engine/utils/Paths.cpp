#include "engine/utils/Paths.h"

#include <fstream>

#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_stdinc.h>

namespace Utils {

std::filesystem::path GetAssetsFolder() {
    return std::filesystem::path(SDL_GetBasePath()) / "assets";
}

std::filesystem::path GetUserFolder(const std::string& gameName) {
    char* prefPath = SDL_GetPrefPath("PotatoThunder", gameName.c_str());
    std::filesystem::path folder = prefPath ? prefPath : ".";
    SDL_free(prefPath);
    std::filesystem::create_directories(folder);
    return folder;
}

std::filesystem::path
ResolveSourceAssetPath(const std::filesystem::path& path) {
    const auto assets = GetAssetsFolder();
    std::error_code error;
    const auto relative = std::filesystem::relative(path, assets, error);
    if (error || relative.empty() || *relative.begin() == "..") {
        return path;
    }
    // Each line: "<path relative to assets>|<absolute source path>"
    std::ifstream sources(assets / ".asset_sources");
    const std::string wanted = relative.generic_string();
    for (std::string line; std::getline(sources, line);) {
        const auto separator = line.find('|');
        if (separator != std::string::npos &&
            line.substr(0, separator) == wanted) {
            std::filesystem::path source = line.substr(separator + 1);
            if (std::filesystem::exists(source)) {
                return source;
            }
        }
    }
    return path;
}

} // namespace Utils
