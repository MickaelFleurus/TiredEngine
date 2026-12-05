#pragma once

#include <deque>
#include <optional>
#include <span>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include "engine/core/Animation.h"
#include "engine/core/Entity.h"
#include "engine/debug/IPanel.h"
#include "engine/utils/StringId.h"

namespace Component {
class CManager;
}

namespace Core {
class CEntityManager;
} // namespace Core

namespace Font {
class CFontHandler;
}

namespace Renderer {
class CSpriteManager;
}

namespace Utils {
class CFileHandler;
}

namespace Debug {
class CEntityPanel : public IPanel {
public:
    CEntityPanel(Core::CEntityManager& entities,
                 Component::CManager& components,
                 const Renderer::CSpriteManager& sprites,
                 Core::CTransformClipLibrary& transformClips,
                 Font::CFontHandler& fonts,
                 const Utils::CFileHandler& fileHandler,
                 const std::vector<Core::SAnimationEvent>& events);

    const char* GetName() const override {
        return "Entities";
    }
    void Draw() override;

private:
    void DrawList();
    void DrawTree(const std::vector<Core::SEntity>& entities);
    bool DrawNode(Core::SEntity entity,
                  std::span<const Core::SEntity> children);
    void DrawParent(Core::SEntity entity);
    void DrawInspector(Core::SEntity entity);
    void DrawTransformAnimator(Core::SEntity entity);
    void RecordEvents();
    void DrawEventLog(Core::SEntity entity);
    void SaveClip(CStringId name);
    void DrawName(Core::SEntity entity);
    void DrawDelete(Core::SEntity entity);
    void DrawAddComponent(Core::SEntity entity,
                          const std::vector<std::string>& fonts,
                          const std::vector<std::string>& sprites);
    std::vector<std::string> GetSpriteNames() const;
    std::vector<std::string> GetFontNames() const;
    std::vector<std::string> GetAnimationNames() const;

    std::optional<Core::SEntity> GetParent(Core::SEntity entity);
    bool IsSelfOrDescendant(Core::SEntity candidate, Core::SEntity ancestor);
    void SetParent(Core::SEntity entity,
                   std::optional<Core::SEntity> newParent);
    void Rename(Core::SEntity entity, const std::string& name);
    void Delete(Core::SEntity entity);

    Core::CEntityManager& mEntities;
    Component::CManager& mComponents;
    const Renderer::CSpriteManager& mSprites;
    Core::CTransformClipLibrary& mTransformClips;
    Font::CFontHandler& mFonts;
    const Utils::CFileHandler& mFileHandler;
    const std::vector<Core::SAnimationEvent>& mAnimationEvents;
    std::deque<std::pair<double, std::string>> mEventLog;
    std::optional<Core::SEntity> mEventLogOwner;
    std::optional<Core::SEntity> mSelected;
    std::string mFilter;
    std::string mNewClipName;
    std::unordered_set<CStringId, CStringIdHash> mDirtyClips;
    std::optional<Core::SEntity> mNameBufferOwner;
    std::string mNameBuffer;
    bool mRenameFailed = false;
};
} // namespace Debug
