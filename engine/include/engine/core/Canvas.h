#pragma once

#include <algorithm>

#include <glm/vec2.hpp>

namespace Core {

// The virtual resolution UI elements are laid out in, whatever the size of
// the window they end up in.
struct SCanvas {
    float height = 1080.0f;
    float aspectRatio = 16.0f / 9.0f;
    float zoom = 1.0f;

    glm::vec2 GetSize() const {
        const float h = height / std::max(zoom, 0.001f);
        return {h * aspectRatio, h};
    }
};

} // namespace Core
