#pragma once

#include <string>

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtc/quaternion.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

#include "engine/core/Entity.h"

// Every built-in component. Adding one means: declare it here, load/save it
// in scene/SceneLoader.cpp, and (optionally) expose it in the inspector.
namespace Component {

// Every entity has one.
struct SLocalTransform {
    glm::vec3 position{0.0f};
    glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f};
    glm::vec3 scale{1.0f};
};

struct SHierarchy {
    Core::SEntity parent = Core::kNullEntity;
};

// Screen-space MSDF text, drawn by the UI renderer at the transform position.
struct SText {
    std::string content;
    std::string fontName;
    float fontSize = 16.0f;
    glm::vec4 color{1.0f};
    bool isAnimated = false;
};

// Screen-space sprite, drawn by the UI renderer at the transform position.
struct SSprite {
    std::string spriteName; // "<atlas>/<sprite>"
    glm::vec4 color{1.0f};
    glm::vec2 size{0.0f}; // <= 0 on an axis: use the sprite's pixel size
    glm::vec2 anchor{0.0f};
    bool maintainAspectRatio = true;
};

} // namespace Component
