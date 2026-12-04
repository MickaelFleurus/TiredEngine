#pragma once

#include <optional>
#include <string>
#include <vector>

#include "engine/core/Entity.h"

namespace Component {
class CManager;
}

namespace Core {

// Creates and destroys entities and owns their names. Names are unique.
class CEntityManager {
public:
    explicit CEntityManager(Component::CManager& components);

    // Creates an entity with a local transform. If `name` is taken, a
    // " (n)" suffix is appended.
    SEntity Create(const std::string& name);
    // Destroys the entity and all its components.
    void Destroy(SEntity entity);
    // Destroys every entity.
    void Clear();

    bool IsAlive(SEntity entity) const;
    const std::string& GetName(SEntity entity) const;
    // Fails if the entity is dead or the name is empty or used by another
    // entity.
    bool Rename(SEntity entity, const std::string& name);
    std::optional<SEntity> Find(const std::string& name) const;
    // Every live entity, in id order.
    std::vector<SEntity> GetEntities() const;

private:
    struct SSlot {
        uint32_t generation = 0;
        bool alive = false;
        std::string name;
    };

    Component::CManager& mComponents;
    std::vector<SSlot> mSlots;
    std::vector<uint32_t> mFreeIds;
};

} // namespace Core
