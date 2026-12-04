#pragma once

#include <cstdint>

#include <glm/vec2.hpp>

namespace Core {
// Where a sprite lives inside its atlas texture.
struct SSpriteRendering {
    uint32_t textureIndex = 0; // bindless texture index
    glm::vec2 uvMin{};
    glm::vec2 uvMax{};
    glm::vec2 pixelSize{};
};
} // namespace Core
