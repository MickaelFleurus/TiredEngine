#pragma once

namespace Component {
class CManager;
struct SLocalTransform;
struct SWorldTransform;
} // namespace Component

namespace Core {
class CEntityManager;

Component::SWorldTransform
ComposeTransform(const Component::SWorldTransform& parent,
                 const Component::SLocalTransform& local);

void UpdateWorldTransforms(const CEntityManager& entities,
                           Component::CManager& components);
} // namespace Core
