#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "engine/core/Entity.h"
#include "engine/debug/Widget.h"

namespace Component {
class CManager;
}
namespace Core {
class CEntityManager;
}
namespace Scene {
class CSceneLoader;
}

namespace Debug {

// Shared by the hierarchy (which sets it) and the inspector (which shows it).
struct SEntitySelection {
    Core::SEntity entity = Core::kNullEntity;
};

class CSceneHierarchy : public IWidget {
public:
    CSceneHierarchy(Core::CEntityManager& entities,
                    Component::CManager& components,
                    SEntitySelection& selection);

    const char* GetName() const override {
        return "Scene Hierarchy";
    }
    void Render() override;

private:
    void RenderNode(Core::SEntity entity);
    void AcceptEntityDrop(std::optional<Core::SEntity> newParent);
    void RenderRenamePopup();

    Core::SEntity CreateEntity(std::optional<Core::SEntity> parent);
    void DestroyRecursive(Core::SEntity entity);
    bool Reparent(Core::SEntity entity, std::optional<Core::SEntity> parent);
    std::optional<Core::SEntity> GetParent(Core::SEntity entity);
    std::vector<Core::SEntity> GetChildren(Core::SEntity entity);

    Core::CEntityManager& mEntities;
    Component::CManager& mComponents;
    SEntitySelection& mSelection;

    std::vector<Core::SEntity> mFrameEntities; // sorted by name, this frame
    std::optional<Core::SEntity> mPendingDestroy;
    Core::SEntity mRenameTarget = Core::kNullEntity;
    std::string mRenameBuffer;
    bool mOpenRenamePopup = false;
    bool mRenameFailed = false;
};

class CEntityInspector : public IWidget {
public:
    CEntityInspector(Core::CEntityManager& entities,
                     Component::CManager& components,
                     SEntitySelection& selection)
        : mEntities(entities), mComponents(components), mSelection(selection) {
    }

    const char* GetName() const override {
        return "Inspector";
    }
    void Render() override;

private:
    Core::CEntityManager& mEntities;
    Component::CManager& mComponents;
    SEntitySelection& mSelection;
};

// Lists the scene files of a folder, loads and saves them.
class CScenesWidget : public IWidget {
public:
    CScenesWidget(Scene::CSceneLoader& loader, std::filesystem::path folder)
        : mLoader(loader), mFolder(std::move(folder)) {
    }

    const char* GetName() const override {
        return "Scenes";
    }
    void Render() override;

private:
    Scene::CSceneLoader& mLoader;
    std::filesystem::path mFolder;
    std::string mStatus;
};

} // namespace Debug
