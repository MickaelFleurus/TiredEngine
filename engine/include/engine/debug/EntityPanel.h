#pragma once

#include <optional>
#include <string>

#include "engine/core/Entity.h"
#include "engine/debug/IPanel.h"

namespace Component {
class CManager;
}

namespace Core {
class CEntityManager;
}

namespace Debug {
class CEntityPanel : public IPanel {
public:
    CEntityPanel(const Core::CEntityManager& entities,
                 Component::CManager& components);

    const char* GetName() const override {
        return "Entities";
    }
    void Draw() override;

private:
    void DrawList();
    void DrawInspector(Core::SEntity entity);

    const Core::CEntityManager& mEntities;
    Component::CManager& mComponents;
    std::optional<Core::SEntity> mSelected;
    std::string mFilter;
};
} // namespace Debug
