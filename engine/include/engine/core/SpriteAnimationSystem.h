#pragma once

#include <cstddef>

#include "engine/core/Entity.h"
#include "engine/core/Playback.h"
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
std::size_t GetFrameIndex(const Component::SSpriteAnimator& animator,
                          const SAnimationClip& clip);

void UpdateSpriteAnimations(Component::CManager& components,
                            const CAnimationLibrary& animations,
                            float deltaTime);

void PlayAnimation(Component::CManager& components, SEntity entity,
                   CStringId clip, EPlayback mode = EPlayback::Loop);
} // namespace Core
