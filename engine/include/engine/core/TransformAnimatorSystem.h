#pragma once

namespace Component {
class CManager;
} // namespace Component

namespace Core {
class CTransformClipLibrary;

void UpdateTransformAnimations(Component::CManager& components,
                               const CTransformClipLibrary& clips,
                               float deltaTime);
} // namespace Core
