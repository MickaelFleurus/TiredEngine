#pragma once

#include "engine/core/Entity.h"
#include "engine/utils/StringId.h"

namespace Component {
class CManager;
struct SSpriteAnimator;
} // namespace Component

namespace Core {
class CAnimationLibrary;
struct SAnimationClip;

void AdvanceAnimator(Component::SSpriteAnimator& animator,
                     const SAnimationClip& clip, float deltaTime);

void UpdateSpriteAnimations(Component::CManager& components,
                            const CAnimationLibrary& animations,
                            float deltaTime);

void PlayAnimation(Component::CManager& components, SEntity entity,
                   CStringId clip);
} // namespace Core
