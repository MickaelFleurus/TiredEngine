#pragma once

#include <filesystem>
#include <string>

namespace Utils {

// "<executable folder>/assets".
std::filesystem::path GetAssetsFolder();

// A per-user writable folder for caches, logs and settings (created if
// missing).
std::filesystem::path GetUserFolder(const std::string& gameName);

// Assets are copied next to the executable at build time. For a copied asset,
// returns the original file in the source tree (from assets/.asset_sources),
// so editor saves can go back to the repository. Otherwise returns `path`.
std::filesystem::path ResolveSourceAssetPath(const std::filesystem::path& path);

} // namespace Utils
