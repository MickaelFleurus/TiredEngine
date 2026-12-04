#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "engine/font/Police.h"

namespace Renderer {
class CTextureManager;
}

namespace Font {

class CFontHandler {
public:
    // Baked atlases are cached in `cacheFolder` and reused while their format
    // version matches.
    CFontHandler(Renderer::CTextureManager& textureManager,
                 std::filesystem::path cacheFolder);

    // Loads every .ttf under `folder`, baking the missing ones in parallel.
    void LoadFonts(const std::filesystem::path& folder);

    // Returns the font named `name` (file name without extension), the first
    // loaded font if there is no such font, or nullptr if none is loaded.
    const CPolice* GetPolice(const std::string& name) const;
    const std::vector<CPolice>& GetPolices() const {
        return mPolices;
    }

private:
    Renderer::CTextureManager& mTextureManager;
    std::filesystem::path mCacheFolder;
    std::vector<CPolice> mPolices;
};

} // namespace Font
