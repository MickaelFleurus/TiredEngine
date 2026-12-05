#pragma once

#include "engine/core/Entity.h"

namespace Component {
class CManager;
struct STransformAnimator;
} // namespace Component

namespace Core {
struct STransformClip;
class CTransformClipLibrary;

const STransformClip* ResolveClip(const Component::STransformAnimator& animator,
                                  const CTransformClipLibrary& clips);

void AdvanceTransformAnimator(Component::STransformAnimator& animator,
                              float duration, float deltaTime);

void UpdateTransformAnimations(Component::CManager& components,
                               const CTransformClipLibrary& clips,
                               float deltaTime);

void RestartTransformAnimation(Component::CManager& components, SEntity entity);
} // namespace Core
