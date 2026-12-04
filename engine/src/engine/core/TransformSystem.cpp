#include "engine/core/TransformSystem.h"

#include <cstdint>
#include <optional>
#include <vector>

#include "engine/component/ComponentManager2.h"
#include "engine/component/TransformComponent.h"
#include "engine/component/UiComponents.h"
#include "engine/core/EntityManager.h"

namespace Core {

Component::SWorldTransform
ComposeTransform(const Component::SWorldTransform& parent,
                 const Component::SLocalTransform& local) {
    return {
        .position = parent.position +
                    parent.rotation * (parent.scale * local.position),
        .rotation = parent.rotation * local.rotation,
        .scale = parent.scale * local.scale,
    };
}

void UpdateWorldTransforms(const CEntityManager& entities,
                           Component::CManager& components) {
    auto& locals = components.GetPool<Component::SLocalTransform>();
    auto& worlds = components.GetPool<Component::SWorldTransform>();
    auto& hierarchies = components.GetPool<Component::SHierarchy>();

    enum class EState : uint8_t { Pending, Computing, Done };
    std::vector<EState> states;

    const auto parentOf = [&](SEntity entity) -> std::optional<SEntity> {
        if (!hierarchies.Has(entity)) {
            return std::nullopt;
        }
        const auto& name = hierarchies.Get(entity).parent;
        if (name.IsEmpty()) {
            return std::nullopt;
        }
        const auto parent = entities.GetEntity(name);
        if (!parent || *parent == entity || !worlds.Has(*parent)) {
            return std::nullopt;
        }
        return parent;
    };

    const auto compute = [&](this const auto& self, SEntity entity) -> void {
        if (entity.id >= states.size()) {
            states.resize(entity.id + 1, EState::Pending);
        }
        if (states[entity.id] != EState::Pending ||
            !locals.Has(entity) || !worlds.Has(entity)) {
            return;
        }
        states[entity.id] = EState::Computing;

        const auto& local = locals.Get(entity);
        Component::SWorldTransform world{local.position, local.rotation,
                                          local.scale};
        if (const auto parent = parentOf(entity)) {
            self(*parent);
            if (states[parent->id] == EState::Done) {
                world = ComposeTransform(worlds.Get(*parent), local);
            }
        }
        worlds.Update(entity, [&world](Component::SWorldTransform& value) {
            value = world;
        });
        states[entity.id] = EState::Done;
    };

    for (const auto entity : entities.GetEntities()) {
        compute(entity);
    }
}

} // namespace Core
