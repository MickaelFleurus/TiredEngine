#include "engine/utils/AssetParser.h"

#include <array>
#include <cstdint>
#include <filesystem>

#include "engine/utils/FileHandler.h"
#include "engine/utils/StringUtils.h"

namespace fs = std::filesystem;
namespace {
constexpr std::string_view kTexturePNGExtension{".png"};
constexpr std::string_view kTextureJPGExtension{".jpg"};
constexpr std::string_view kFontExtension{".ttf"};
constexpr std::string_view kVertexShaderExtension{".vert"};
constexpr std::string_view kFragmentShaderExtension{".frag"};

constexpr std::string_view kMetadataJson{".json"};
constexpr std::string_view kMetadataYaml{".yaml"};
constexpr std::array<std::string_view, 2> kMetadataExtensions{kMetadataJson,
                                                              kMetadataYaml};

std::optional<fs::path> SearchMetaFile(fs::path filePath) {
    for (const auto& ext : kMetadataExtensions) {
        filePath.replace_extension(ext);
        if (fs::exists(filePath)) {
            return filePath;
        }
    }
    return std::nullopt;
}

// Number and total size of the regular files directly inside `path`
// (subfolders are not included).
std::pair<std::uint64_t, std::uint64_t> MeasureFolderFiles(const fs::path& path) {
    std::uint64_t count = 0;
    std::uint64_t size = 0;
    for (const auto& entry : fs::directory_iterator(path)) {
        if (entry.is_regular_file()) {
            ++count;
            size += entry.file_size();
        }
    }
    return {count, size};
}

constexpr std::array<std::string_view, 5> kAssetExtensions{
    kTexturePNGExtension, kTextureJPGExtension, kFontExtension,
    kVertexShaderExtension, kFragmentShaderExtension};

constexpr EAssetType ExtToType(const char* ext) {
    if (ext == kTexturePNGExtension) {
        return EAssetType::Texture;
    } else if (ext == kTextureJPGExtension) {
        return EAssetType::Texture;
    } else if (ext == kFontExtension) {
        return EAssetType::Font;
    } else if (ext == kVertexShaderExtension) {
        return EAssetType::Shader;
    } else if (ext == kFragmentShaderExtension) {
        return EAssetType::Shader;
    }
    return EAssetType::Unknown;
};

} // namespace

CAssetParser::CAssetParser(Utils::CFileHandler& fileHandler)
    : mFileHandler(fileHandler) {
}

void CAssetParser::Parse() {
    for (auto& folder : mMonitoredFolders) {
        for (const auto& entry :
             fs::recursive_directory_iterator(folder.path)) {
            if (fs::is_directory(entry)) {
                continue;
            }
            const auto path = entry.path();
            const auto extension = path.extension();
            const auto type = ExtToType(extension.c_str());
            const SAssetKey key{Utils::ToLowercase(path.stem().string()), type};
            if (type == EAssetType::Unknown || mAssets.contains(key)) {
                continue;
            }
            mAssets.emplace(key, SAsset{
                                     .mType = type,
                                     .mMetadata = SearchMetaFile(path),
                                     .mPath = path,
                                 });
        }
        folder.lastWriteTime = fs::last_write_time(folder.path);
    }
}

void CAssetParser::InitializeMonitoredFolders() {
    mMonitoredFolders.clear();
    const auto paths = {mFileHandler.GetAssetsFolder(),
                        mFileHandler.GetTempFolder()};
    for (const auto& path : paths) {
        ParseMonitoredFolder(path);
    }
    Parse();
}

void CAssetParser::ParseMonitoredFolder(fs::path p) {
    // The log folder changes on every log line and holds no assets.
    const auto logFolder =
        (fs::path(mFileHandler.GetTempFolder()) / "logs").lexically_normal();
    std::vector<fs::path> toExplore;
    for (const auto& item : std::filesystem::directory_iterator(p)) {
        if (item.is_directory() &&
            item.path().lexically_normal() != logFolder) {
            toExplore.push_back(item);
        }
    }
    // Subfolders are monitored on their own, so only this folder's files
    // are measured here, the same way HasFoldersChanged measures them.
    const auto [fileCount, folderSize] = MeasureFolderFiles(p);
    mMonitoredFolders.push_back({.path = p,
                                 .lastWriteTime = fs::last_write_time(p),
                                 .fileCount = fileCount,
                                 .folderSize = folderSize});
    for (const auto& folder : toExplore) {
        ParseMonitoredFolder(folder);
    }
}

bool CAssetParser::HasFoldersChanged() const {
    for (const auto& folder : mMonitoredFolders) {
        if (!fs::exists(folder.path)) {
            return true; // Folder deleted
        }
        if (fs::last_write_time(folder.path) != folder.lastWriteTime) {
            return true; // Folder modified
        }

        const auto [fileCount, folderSize] = MeasureFolderFiles(folder.path);
        if (fileCount != folder.fileCount || folderSize != folder.folderSize) {
            return true; // A file was added, removed or resized
        }
    }
    return false;
}

void CAssetParser::CheckAndUpdateAssets() {
    // Called every frame, but checking stats every monitored folder and file
    // on disk: once a second is plenty for hot reload.
    const auto now = std::chrono::steady_clock::now();
    if (now - mLastCheck < std::chrono::seconds(1)) {
        return;
    }
    mLastCheck = now;

    if (HasFoldersChanged()) {
        mAssets.clear();
        InitializeMonitoredFolders(); // also re-parses everything
    }
}

std::vector<SAsset> CAssetParser::Get(EAssetType type) const {
    std::vector<SAsset> assets;
    for (const auto& asset : mAssets) {
        if (asset.first.type == type) {
            assets.push_back(asset.second);
        }
    }
    return std::move(assets);
}

std::optional<std::reference_wrapper<const SAsset>>
CAssetParser::Get(EAssetType type, const std::string& name) const {
    const SAssetKey key{Utils::ToLowercase(name), type};
    if (!mAssets.contains(key)) {
        return std::nullopt;
    }
    return mAssets.at(key);
}
