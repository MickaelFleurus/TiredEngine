#pragma once

#include <optional>
#include <string>
#include <vector>

#include "engine/core/Entity.h"
#include "engine/debug/IPanel.h"

namespace Component {
class CManager;
}

namespace Core {
class CEntityManager;
}

namespace Font {
class CFontHandler;
}

namespace Renderer {
class CSpriteManager;
}

namespace Debug {
class CEntityPanel : public IPanel {
public:
    CEntityPanel(Core::CEntityManager& entities,
                 Component::CManager& components,
                 const Renderer::CSpriteManager& sprites,
                 Font::CFontHandler& fonts);

    const char* GetName() const override {
        return "Entities";
    }
    void Draw() override;

private:
    void DrawList();
    void DrawInspector(Core::SEntity entity);
    void DrawName(Core::SEntity entity);
    void DrawDelete(Core::SEntity entity);
    void DrawAddComponent(Core::SEntity entity,
                          const std::vector<std::string>& fonts,
                          const std::vector<std::string>& sprites);
    std::vector<std::string> GetSpriteNames() const;
    std::vector<std::string> GetFontNames() const;

    void Rename(Core::SEntity entity, const std::string& name);
    void Delete(Core::SEntity entity);

    Core::CEntityManager& mEntities;
    Component::CManager& mComponents;
    const Renderer::CSpriteManager& mSprites;
    Font::CFontHandler& mFonts;
    std::optional<Core::SEntity> mSelected;
    std::string mFilter;
    std::optional<Core::SEntity> mNameBufferOwner;
    std::string mNameBuffer;
    bool mRenameFailed = false;
};
} // namespace Debug
