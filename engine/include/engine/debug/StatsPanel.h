#pragma once

#include <array>
#include <cstddef>

#include "engine/debug/IPanel.h"

namespace Component {
class CManager;
}

namespace Core {
class CEntityManager;
}

namespace Debug {
class CStatsPanel : public IPanel {
public:
    CStatsPanel(const Core::CEntityManager& entities,
                Component::CManager& components);

    const char* GetName() const override {
        return "Stats";
    }
    void Draw() override;

private:
    const Core::CEntityManager& mEntities;
    Component::CManager& mComponents;
    std::array<float, 240> mFrameTimes{};
    std::size_t mNextFrame = 0;
};
} // namespace Debug
