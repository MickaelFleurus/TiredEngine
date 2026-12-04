#include "engine/renderer/SpriteManager.h"

#include "engine/renderer/TextureManager.h"
#include "engine/utils/Logger.h"

#include "AtlasReader.h"

namespace Renderer {

CSpriteManager::CSpriteManager(CTextureManager& textureManager)
    : mTextureManager(textureManager) {
}

void CSpriteManager::LoadAtlases(const std::filesystem::path& folder) {
    if (!std::filesystem::is_directory(folder)) {
        LOG_WARNING("No sprite folder at {}", folder.string());
        return;
    }
    for (const auto& entry : std::filesystem::directory_iterator{folder}) {
        if (entry.path().extension() != ".json") {
            continue;
        }
        const auto metadata = AtlasReader::ParseMetadata(entry.path());
        for (const auto& atlas : metadata.atlases) {
            const auto texture = mTextureManager.Load(folder / atlas.fileName);
            if (!texture) {
                continue;
            }
            const glm::vec2 atlasSize{static_cast<float>(atlas.width),
                                      static_cast<float>(atlas.height)};
            for (const auto& sprite : atlas.entries) {
                const glm::vec2 position{static_cast<float>(sprite.x),
                                         static_cast<float>(sprite.y)};
                const glm::vec2 size{static_cast<float>(sprite.width),
                                     static_cast<float>(sprite.height)};
                mSprites[metadata.name + "/" + sprite.fileName] = {
                    .textureIndex = *texture,
                    .uvMin = position / atlasSize,
                    .uvMax = (position + size) / atlasSize,
                    .pixelSize = size,
                };
            }
        }
    }
}

std::optional<Core::SSpriteRendering>
CSpriteManager::GetSpriteInfo(const std::string& spriteName) const {
    if (auto it = mSprites.find(spriteName); it != mSprites.end()) {
        return it->second;
    }
    return std::nullopt;
}

} // namespace Renderer
