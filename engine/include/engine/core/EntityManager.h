#pragma once

#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "engine/core/Entity.h"
#include "engine/utils/StringId.h"

namespace Component {
class CManager;
}

namespace Core {
class CEntityManager {
public:
    explicit CEntityManager(Component::CManager& componentManager);
    SEntity Create(CStringId name);
    bool Rename(SEntity entity, const std::string& name);
    // The entity's name (empty if the entity is not alive).
    const CStringId& GetName(SEntity entity) const;

    void Destroy(SEntity e);
    // Destroys every entity.
    void Clear();

    bool IsAlive(SEntity e) const;

    std::optional<SEntity> GetEntity(CStringId name) const;
    std::vector<SEntity> GetEntities() const;

private:
    std::vector<uint32_t> mEntityGeneration;
    std::vector<uint32_t> mFreeIndices;
    std::vector<CStringId> mNames; // indexed by entity id
    std::unordered_map<CStringId, uint32_t, CStringIdHash> mEntityNames;
    Component::CManager& mComponentManager;
};
} // namespace Core
