#pragma once

#include "engine/core/Entity.h"

namespace Component {
class CManager;
struct STransformAnimator;
} // namespace Component

namespace Core {
void AdvanceTransformAnimator(Component::STransformAnimator& animator,
                              float deltaTime);

void UpdateTransformAnimations(Component::CManager& components,
                               float deltaTime);

void RestartTransformAnimation(Component::CManager& components, SEntity entity);
} // namespace Core
