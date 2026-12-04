#pragma once

#include <filesystem>
#include <map>
#include <optional>
#include <string>

#include "engine/core/Sprite.h"

namespace Renderer {
class CTextureManager;

// Loads the sprite atlases produced by TiredPacker. Sprites are named
// "<atlas>/<sprite file>", e.g. "paddles/Hearts.png".
class CSpriteManager {
public:
    explicit CSpriteManager(CTextureManager& textureManager);

    // Loads every atlas metadata file (*.json) found in `folder`.
    void LoadAtlases(const std::filesystem::path& folder);

    std::optional<Core::SSpriteRendering>
    GetSpriteInfo(const std::string& spriteName) const;
    // Sorted by name.
    const std::map<std::string, Core::SSpriteRendering>& GetSprites() const {
        return mSprites;
    }

private:
    CTextureManager& mTextureManager;
    std::map<std::string, Core::SSpriteRendering> mSprites;
};
} // namespace Renderer
