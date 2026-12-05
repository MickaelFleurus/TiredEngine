#include "engine/utils/FileHandler.h"

#include <filesystem>
#include <format>
#include <fstream>
#include <sstream>
#include <string>

#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_log.h>
#include <SDL3/SDL_surface.h>
#include <SDL3/SDL_system.h>
#include <SDL3_image/SDL_image.h>

namespace {
constexpr const char* kCompanyName = "PotatoThunder";
constexpr const char* kAssetsFolderPath = "assets/";
constexpr const char* kAssetManifest = "asset_manifest.txt";

std::string HandleSDLPath(char* sdlPath) {
    std::string path;
    if (sdlPath) {
        path = std::string(sdlPath);
        SDL_free(sdlPath);
    }
    return path;
}

std::string LoadBundledText(const char* path) {
    std::size_t size = 0;
    void* data = SDL_LoadFile(path, &size);
    if (!data) {
        return {};
    }
    std::string text(static_cast<const char*>(data), size);
    SDL_free(data);
    return text;
}

std::string FirstLine(const std::string& text) {
    return text.substr(0, text.find('\n'));
}

std::filesystem::path ResolveAssetFolder() {
#ifdef __ANDROID__
    const std::filesystem::path folder =
        std::filesystem::path(SDL_GetAndroidInternalStoragePath()) / "assets";
    if (!Utils::ExtractBundledAssets(folder)) {
        SDL_Log("Could not extract the bundled assets to %s",
                folder.string().c_str());
    }
    return folder;
#else
    return std::format("{}{}", SDL_GetBasePath(), kAssetsFolderPath);
#endif
}

} // namespace

namespace Utils {

bool ExtractBundledAssets(const std::filesystem::path& destination) {
    const std::string manifest = LoadBundledText(kAssetManifest);
    if (manifest.empty()) {
        SDL_Log("No bundled %s found", kAssetManifest);
        return false;
    }
    const auto installedManifest = destination / kAssetManifest;
    if (std::ifstream installed{installedManifest}) {
        std::string stamp;
        std::getline(installed, stamp);
        if (stamp == FirstLine(manifest)) {
            return true;
        }
    }

    std::istringstream lines(manifest);
    std::string relativePath;
    std::getline(lines, relativePath);
    while (std::getline(lines, relativePath)) {
        if (relativePath.empty()) {
            continue;
        }
        std::size_t size = 0;
        void* data = SDL_LoadFile(relativePath.c_str(), &size);
        if (!data) {
            SDL_Log("Could not read bundled asset %s: %s", relativePath.c_str(),
                    SDL_GetError());
            return false;
        }
        const auto target = destination / relativePath;
        std::filesystem::create_directories(target.parent_path());
        std::ofstream output(target, std::ios::binary | std::ios::trunc);
        output.write(static_cast<const char*>(data),
                     static_cast<std::streamsize>(size));
        SDL_free(data);
        if (!output) {
            SDL_Log("Could not write %s", target.string().c_str());
            return false;
        }
    }

    std::ofstream installed(installedManifest, std::ios::trunc);
    installed << manifest;
    return static_cast<bool>(installed);
}

CFileHandler::CFileHandler() : mAssetFolder(ResolveAssetFolder()) {
}

void CFileHandler::CreateTempFolder(const std::string& gameName) {
    mTempFolder =
        HandleSDLPath(SDL_GetPrefPath(kCompanyName, gameName.c_str()));
    std::filesystem::create_directories(mTempFolder);
    std::filesystem::create_directories(mTempFolder / "textures/");
    std::filesystem::create_directories(mTempFolder / "logs/");
}

std::string CFileHandler::GetTempFolder() const {
    return mTempFolder;
}

std::string CFileHandler::GetAssetsFolder(std::string type) const {
    return (mAssetFolder / type).string();
}

std::filesystem::path CFileHandler::ResolveSourceAssetPath(
    const std::filesystem::path& runtimePath) const {
    std::error_code error;
    const auto relativePath =
        std::filesystem::relative(runtimePath, mAssetFolder, error);
    if (error || relativePath.empty() || relativePath.is_absolute() ||
        *relativePath.begin() == "..") {
        return runtimePath;
    }

    const auto sourceMap = mAssetFolder / ".asset_sources";
    std::ifstream input(sourceMap);
    std::string line;
    const auto requested = relativePath.generic_string();
    const auto requestedFolder = relativePath.parent_path().generic_string();
    std::filesystem::path sibling;
    while (std::getline(input, line)) {
        const auto separator = line.find('|');
        if (separator == std::string::npos) {
            continue;
        }
        const std::filesystem::path key{line.substr(0, separator)};
        const std::filesystem::path source{line.substr(separator + 1)};
        if (key.generic_string() == requested &&
            std::filesystem::exists(source)) {
            return source;
        }
        if (sibling.empty() &&
            key.parent_path().generic_string() == requestedFolder) {
            sibling = source.parent_path() / relativePath.filename();
        }
    }
    if (!sibling.empty() &&
        std::filesystem::is_directory(sibling.parent_path(), error)) {
        return sibling;
    }
    return runtimePath;
}

bool CFileHandler::DoesFileExist(const std::string& filePath) const {
    return std::filesystem::exists(filePath);
}

bool CFileHandler::SaveTextureFile(const std::string& fileName,
                                   SDL_Surface* surface,
                                   ETextureExtension ext) const {

    auto completePath = mTempFolder / "textures" / fileName;
    if (ext == ETextureExtension::JPG) {
        completePath += ".jpg";
        return IMG_SaveJPG(surface, completePath.c_str(), 100);
    } else {
        completePath += ".png";
        return IMG_SavePNG(surface, completePath.c_str());
    }
}

bool CFileHandler::SaveJson(const std::string& fileName,
                            const std::string& folderName,
                            const nlohmann::json& data) const {

    std::filesystem::path completePath = mTempFolder / folderName;

    std::filesystem::create_directories(completePath);
    completePath.append(fileName + ".json");
    std::ofstream fileStream(completePath.c_str(), std::ios::out);
    if (!fileStream.is_open()) {
        return false;
    }

    fileStream << std::setw(4) << data << std::endl;
    fileStream.close();
    return true;
}

nlohmann::json CFileHandler::LoadJson(const std::string& filePath) const {
    std::ifstream fileStream(filePath, std::ios::in);
    if (!fileStream.is_open()) {
        return nlohmann::json{};
    }
    return nlohmann::json::parse(fileStream);
}

SDL_Surface* CFileHandler::LoadTextureFile(const std::string& filePath) const {
    return IMG_Load(filePath.c_str());
}

} // namespace Utils
