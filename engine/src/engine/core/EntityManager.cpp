#include "engine/core/EntityManager.h"

#include <format>

#include "engine/component/ComponentManager.h"
#include "engine/component/Components.h"

namespace Core {

CEntityManager::CEntityManager(Component::CManager& components)
    : mComponents(components) {
}

SEntity CEntityManager::Create(const std::string& name) {
    const std::string base = name.empty() ? "Entity" : name;
    std::string uniqueName = base;
    for (int suffix = 2; Find(uniqueName); ++suffix) {
        uniqueName = std::format("{} ({})", base, suffix);
    }

    uint32_t id;
    if (!mFreeIds.empty()) {
        id = mFreeIds.back();
        mFreeIds.pop_back();
    } else {
        id = static_cast<uint32_t>(mSlots.size());
        mSlots.emplace_back();
    }
    SSlot& slot = mSlots[id];
    slot.alive = true;
    slot.name = std::move(uniqueName);

    const SEntity entity{id, slot.generation};
    mComponents.Add<Component::SLocalTransform>(entity);
    return entity;
}

void CEntityManager::Destroy(SEntity entity) {
    if (!IsAlive(entity)) {
        return;
    }
    mComponents.RemoveAll(entity);
    SSlot& slot = mSlots[entity.id];
    slot.alive = false;
    slot.name.clear();
    ++slot.generation;
    mFreeIds.push_back(entity.id);
}

void CEntityManager::Clear() {
    for (const SEntity entity : GetEntities()) {
        Destroy(entity);
    }
}

bool CEntityManager::IsAlive(SEntity entity) const {
    return entity.id < mSlots.size() && mSlots[entity.id].alive &&
           mSlots[entity.id].generation == entity.generation;
}

const std::string& CEntityManager::GetName(SEntity entity) const {
    static const std::string kDead = "<dead entity>";
    return IsAlive(entity) ? mSlots[entity.id].name : kDead;
}

bool CEntityManager::Rename(SEntity entity, const std::string& name) {
    if (!IsAlive(entity) || name.empty()) {
        return false;
    }
    if (auto existing = Find(name); existing && *existing != entity) {
        return false;
    }
    mSlots[entity.id].name = name;
    return true;
}

std::optional<SEntity> CEntityManager::Find(const std::string& name) const {
    for (uint32_t id = 0; id < mSlots.size(); ++id) {
        if (mSlots[id].alive && mSlots[id].name == name) {
            return SEntity{id, mSlots[id].generation};
        }
    }
    return std::nullopt;
}

std::vector<SEntity> CEntityManager::GetEntities() const {
    std::vector<SEntity> entities;
    for (uint32_t id = 0; id < mSlots.size(); ++id) {
        if (mSlots[id].alive) {
            entities.push_back({id, mSlots[id].generation});
        }
    }
    return entities;
}

} // namespace Core
