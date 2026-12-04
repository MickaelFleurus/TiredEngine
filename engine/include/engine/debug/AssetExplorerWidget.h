#pragma once

#include <filesystem>
#include <string>

#include "engine/debug/Widget.h"

namespace Debug {
class CAssetExplorerWidget : public IWidget {
public:
    explicit CAssetExplorerWidget(std::filesystem::path root)
        : mRoot(std::move(root)) {
    }

    const char* GetName() const override {
        return "Assets";
    }
    void Render() override;

private:
    void RenderDirectory(const std::filesystem::path& directory,
                         const std::filesystem::path& root);
    void RenderFiles(const std::filesystem::path& directory,
                     const std::filesystem::path& root);
    void RenderFileDetails(const std::filesystem::path& root);

    std::filesystem::path mRoot;
    std::filesystem::path mSelectedFolder;
    std::filesystem::path mSelectedAsset;
    std::string mFilter;
};
} // namespace Debug
