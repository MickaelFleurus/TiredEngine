#include "engine/core/EntityManager.h"

#include <format>

#include "engine/component/ComponentManager2.h"
#include "engine/component/TransformComponent.h"
#include "engine/core/Entity.h"

namespace Core {

CEntityManager::CEntityManager(Component::CManager& componentManager)
    : mComponentManager(componentManager) {
}

SEntity CEntityManager::Create(CStringId name) {
#ifdef EDITOR_MODE
    const std::string base = name.GetName();
    for (int suffix = 2; mEntityNames.contains(name); ++suffix) {
        name = CStringId{std::format("{} ({})", base, suffix)};
    }
#endif
    uint32_t index;
    if (!mFreeIndices.empty()) {
        index = mFreeIndices.back();
        mFreeIndices.pop_back();
    } else {
        index = static_cast<uint32_t>(mEntityGeneration.size());
        mEntityGeneration.push_back(0);
        mNames.emplace_back();
    }
    mEntityNames.try_emplace(name, index);
    mNames[index] = name;
    SEntity entity{index, mEntityGeneration[index]};

    auto& localTransformPool =
        mComponentManager.GetPool<Component::SLocalTransform>();
    localTransformPool.Create(entity);
    auto& worldTransformPool =
        mComponentManager.GetPool<Component::SWorldTransform>();
    worldTransformPool.Create(entity);
    return entity;
}

bool CEntityManager::Rename(SEntity entity, const std::string& name) {
    if (!IsAlive(entity) || name.empty()) {
        return false;
    }

    const CStringId newName{name};
    const auto existing = mEntityNames.find(newName);
    if (existing != mEntityNames.end() && existing->second != entity.id) {
        return false;
    }

    const auto current = mEntityNames.find(mNames[entity.id]);
    if (current == mEntityNames.end() || current->second != entity.id) {
        return false;
    }

    mEntityNames.erase(current);
    mEntityNames.emplace(newName, entity.id);
    mNames[entity.id] = newName;
    return true;
}

const CStringId& CEntityManager::GetName(SEntity entity) const {
    static const CStringId kNoName{};
    return IsAlive(entity) ? mNames[entity.id] : kNoName;
}

void CEntityManager::Destroy(SEntity e) {
    if (!IsAlive(e)) {
        return;
    }
    mComponentManager.DestroyComponents(e);
    if (const auto it = mEntityNames.find(mNames[e.id]);
        it != mEntityNames.end() && it->second == e.id) {
        mEntityNames.erase(it);
    }
    mNames[e.id] = CStringId{};
    mEntityGeneration[e.id]++;
    mFreeIndices.push_back(e.id);
}

void CEntityManager::Clear() {
    for (const auto entity : GetEntities()) {
        Destroy(entity);
    }
}

bool CEntityManager::IsAlive(SEntity e) const {
    return e.id < mEntityGeneration.size() &&
           mEntityGeneration[e.id] == e.generation;
}

std::optional<SEntity> CEntityManager::GetEntity(CStringId name) const {
    auto it = mEntityNames.find(name);
    if (it != mEntityNames.end()) {
        uint32_t index = it->second;
        return SEntity{index, mEntityGeneration[index]};
    }
    return std::nullopt;
}

std::vector<SEntity> CEntityManager::GetEntities() const {
    std::vector<SEntity> entities;
    entities.reserve(mEntityNames.size());
    for (const auto& [name, id] : mEntityNames) {
        if (id < mEntityGeneration.size()) {
            entities.push_back({id, mEntityGeneration[id]});
        }
    }
    return entities;
}

} // namespace Core
