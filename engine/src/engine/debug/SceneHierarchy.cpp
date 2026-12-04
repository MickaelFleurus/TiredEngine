#include "engine/debug/SceneHierarchy.h"

#include <algorithm>
#include <cstring>
#include <unordered_set>

#include <glm/gtc/quaternion.hpp>
#include <imgui.h>
#include <imgui_stdlib.h>

#include "engine/component/ComponentManager.h"
#include "engine/component/Components.h"
#include "engine/core/EntityManager.h"
#include "engine/scene/SceneLoader.h"
#include "engine/utils/Paths.h"

namespace {
constexpr const char* kEntityPayload = "ENTITY";
constexpr const char* kRenamePopup = "Rename Entity";
} // namespace

namespace Debug {

// --- Scene hierarchy --------------------------------------------------------

CSceneHierarchy::CSceneHierarchy(Core::CEntityManager& entities,
                                 Component::CManager& components,
                                 SEntitySelection& selection)
    : mEntities(entities), mComponents(components), mSelection(selection) {
}

std::optional<Core::SEntity> CSceneHierarchy::GetParent(Core::SEntity entity) {
    const auto* hierarchy = mComponents.TryGet<Component::SHierarchy>(entity);
    if (hierarchy && mEntities.IsAlive(hierarchy->parent)) {
        return hierarchy->parent;
    }
    return std::nullopt;
}

std::vector<Core::SEntity> CSceneHierarchy::GetChildren(Core::SEntity entity) {
    std::vector<Core::SEntity> children;
    for (const auto candidate : mFrameEntities) {
        if (GetParent(candidate) == entity) {
            children.push_back(candidate);
        }
    }
    return children;
}

void CSceneHierarchy::Render() {
    if (!ImGui::Begin(GetName(), &mVisible)) {
        ImGui::End();
        return;
    }

    mFrameEntities = mEntities.GetEntities();
    std::ranges::sort(mFrameEntities, {}, [this](Core::SEntity entity) {
        return mEntities.GetName(entity);
    });

    if (ImGui::Button("+ Entity")) {
        CreateEntity(std::nullopt);
    }
    ImGui::Button("Drop here to make a root", ImVec2(-1.0f, 0.0f));
    AcceptEntityDrop(std::nullopt);

    for (const auto entity : mFrameEntities) {
        if (!GetParent(entity)) {
            RenderNode(entity);
        }
    }

    if (ImGui::BeginPopupContextWindow("HierarchyContext",
                                       ImGuiPopupFlags_MouseButtonRight |
                                           ImGuiPopupFlags_NoOpenOverItems)) {
        if (ImGui::MenuItem("Add Entity")) {
            CreateEntity(std::nullopt);
        }
        ImGui::EndPopup();
    }
    RenderRenamePopup();
    ImGui::End();

    // Deferred so the tree is never drawn half-destroyed.
    if (mPendingDestroy) {
        DestroyRecursive(*mPendingDestroy);
        mPendingDestroy.reset();
    }
}

void CSceneHierarchy::RenderNode(Core::SEntity entity) {
    const auto children = GetChildren(entity);
    const std::string& name = mEntities.GetName(entity);

    ImGuiTreeNodeFlags flags =
        ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;
    if (children.empty()) {
        flags |= ImGuiTreeNodeFlags_Leaf;
    }
    if (mSelection.entity == entity) {
        flags |= ImGuiTreeNodeFlags_Selected;
    }

    ImGui::PushID(static_cast<int>(entity.id));
    const bool open = ImGui::TreeNodeEx(name.c_str(), flags);
    if (ImGui::IsItemClicked()) {
        mSelection.entity = entity;
    }
    const bool renameRequested =
        ImGui::IsItemHovered() &&
        ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);

    if (ImGui::BeginDragDropSource()) {
        ImGui::SetDragDropPayload(kEntityPayload, &entity, sizeof(entity));
        ImGui::TextUnformatted(name.c_str());
        ImGui::EndDragDropSource();
    }
    AcceptEntityDrop(entity);

    bool rename = renameRequested;
    if (ImGui::BeginPopupContextItem("EntityContext")) {
        if (ImGui::MenuItem("Add Child Entity")) {
            CreateEntity(entity);
        }
        rename |= ImGui::MenuItem("Rename");
        ImGui::Separator();
        if (ImGui::MenuItem("Delete")) {
            mPendingDestroy = entity;
        }
        ImGui::EndPopup();
    }
    if (rename) {
        mRenameTarget = entity;
        mRenameBuffer = name;
        mRenameFailed = false;
        mOpenRenamePopup = true;
    }

    if (open) {
        for (const auto child : children) {
            RenderNode(child);
        }
        ImGui::TreePop();
    }
    ImGui::PopID();
}

void CSceneHierarchy::AcceptEntityDrop(std::optional<Core::SEntity> newParent) {
    if (!ImGui::BeginDragDropTarget()) {
        return;
    }
    if (const ImGuiPayload* payload =
            ImGui::AcceptDragDropPayload(kEntityPayload)) {
        Core::SEntity dropped;
        std::memcpy(&dropped, payload->Data, sizeof(dropped));
        Reparent(dropped, newParent);
    }
    ImGui::EndDragDropTarget();
}

void CSceneHierarchy::RenderRenamePopup() {
    if (mOpenRenamePopup) {
        ImGui::OpenPopup(kRenamePopup);
        mOpenRenamePopup = false;
    }
    if (!ImGui::BeginPopupModal(kRenamePopup, nullptr,
                                ImGuiWindowFlags_AlwaysAutoResize)) {
        return;
    }
    if (ImGui::IsWindowAppearing()) {
        ImGui::SetKeyboardFocusHere();
    }
    const bool submitted =
        ImGui::InputText("##Name", &mRenameBuffer,
                         ImGuiInputTextFlags_EnterReturnsTrue |
                             ImGuiInputTextFlags_AutoSelectAll);
    if (mRenameFailed) {
        ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.3f, 1.0f),
                           "Name is empty or already in use.");
    }
    if (ImGui::Button("Rename") || submitted) {
        mRenameFailed = !mEntities.Rename(mRenameTarget, mRenameBuffer);
        if (!mRenameFailed) {
            ImGui::CloseCurrentPopup();
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel")) {
        ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
}

Core::SEntity
CSceneHierarchy::CreateEntity(std::optional<Core::SEntity> parent) {
    const auto entity = mEntities.Create("Entity");
    if (parent) {
        Reparent(entity, parent);
    }
    mSelection.entity = entity;
    return entity;
}

void CSceneHierarchy::DestroyRecursive(Core::SEntity entity) {
    // Children are found through the full entity list: mFrameEntities may
    // not contain entities created this frame.
    const auto all = mEntities.GetEntities();
    for (const auto candidate : all) {
        if (GetParent(candidate) == entity) {
            DestroyRecursive(candidate);
        }
    }
    mEntities.Destroy(entity);
}

bool CSceneHierarchy::Reparent(Core::SEntity entity,
                               std::optional<Core::SEntity> parent) {
    if (!mEntities.IsAlive(entity)) {
        return false;
    }
    if (!parent) {
        mComponents.Remove<Component::SHierarchy>(entity);
        return true;
    }
    // Refuse to create a cycle: `parent` must not be `entity` or below it.
    std::unordered_set<uint32_t> visited;
    for (auto current = parent; current; current = GetParent(*current)) {
        if (*current == entity || !visited.insert(current->id).second) {
            return false;
        }
    }
    mComponents.Add<Component::SHierarchy>(entity).parent = *parent;
    return true;
}

// --- Inspector --------------------------------------------------------------

void CEntityInspector::Render() {
    if (!ImGui::Begin(GetName(), &mVisible)) {
        ImGui::End();
        return;
    }
    const Core::SEntity entity = mSelection.entity;
    if (!mEntities.IsAlive(entity)) {
        ImGui::TextDisabled("Select an entity to inspect its components.");
        ImGui::End();
        return;
    }
    ImGui::TextUnformatted(mEntities.GetName(entity).c_str());

    if (auto* transform =
            mComponents.TryGet<Component::SLocalTransform>(entity);
        transform &&
        ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::DragFloat3("Position", &transform->position.x, 0.05f);
        glm::vec3 euler = glm::degrees(glm::eulerAngles(transform->rotation));
        if (ImGui::DragFloat3("Rotation", &euler.x, 0.5f)) {
            transform->rotation = glm::quat(glm::radians(euler));
        }
        ImGui::DragFloat3("Scale", &transform->scale.x, 0.05f);
    }

    if (auto* sprite = mComponents.TryGet<Component::SSprite>(entity)) {
        ImGui::SeparatorText("Sprite Renderer");
        ImGui::InputText("Sprite", &sprite->spriteName);
        ImGui::DragFloat2("Size", &sprite->size.x, 1.0f);
        ImGui::DragFloat2("Anchor", &sprite->anchor.x, 0.01f, 0.0f, 1.0f);
        ImGui::ColorEdit4("Sprite Color", &sprite->color.x);
        ImGui::Checkbox("Maintain Aspect Ratio", &sprite->maintainAspectRatio);
        if (ImGui::Button("Remove Sprite")) {
            mComponents.Remove<Component::SSprite>(entity);
        }
    }

    if (auto* text = mComponents.TryGet<Component::SText>(entity)) {
        ImGui::SeparatorText("Text");
        ImGui::InputTextMultiline("Content", &text->content,
                                  ImVec2(-1.0f, 70.0f));
        ImGui::InputText("Font", &text->fontName);
        ImGui::DragFloat("Font Size", &text->fontSize, 0.5f, 1.0f, 256.0f);
        ImGui::ColorEdit4("Text Color", &text->color.x);
        ImGui::Checkbox("Animated", &text->isAnimated);
        if (ImGui::Button("Remove Text")) {
            mComponents.Remove<Component::SText>(entity);
        }
    }

    ImGui::Separator();
    if (!mComponents.Has<Component::SSprite>(entity) &&
        ImGui::Button("Add Sprite")) {
        mComponents.Add<Component::SSprite>(entity);
    }
    ImGui::SameLine();
    if (!mComponents.Has<Component::SText>(entity) &&
        ImGui::Button("Add Text")) {
        mComponents.Add<Component::SText>(entity).fontName = "arial";
    }
    ImGui::End();
}

// --- Scenes -----------------------------------------------------------------

void CScenesWidget::Render() {
    if (!ImGui::Begin(GetName(), &mVisible)) {
        ImGui::End();
        return;
    }

    const auto& current = mLoader.GetCurrentPath();
    ImGui::Text("Current: %s", current.empty()
                                   ? "(none)"
                                   : current.filename().string().c_str());
    if (!current.empty() && ImGui::Button("Save")) {
        // Save next to the executable and back into the source tree.
        const auto source = Utils::ResolveSourceAssetPath(current);
        bool saved = mLoader.Save(current);
        if (source != current) {
            saved = mLoader.Save(source) && saved;
        }
        mStatus = saved ? "Saved." : "Failed to save!";
    }
    if (!mStatus.empty()) {
        ImGui::SameLine();
        ImGui::TextUnformatted(mStatus.c_str());
    }

    ImGui::SeparatorText("Scene files (double-click to load)");
    std::error_code error;
    for (const auto& entry :
         std::filesystem::directory_iterator(mFolder, error)) {
        if (entry.path().extension() != ".json") {
            continue;
        }
        const bool selected = entry.path() == current;
        if (ImGui::Selectable(entry.path().stem().string().c_str(), selected,
                              ImGuiSelectableFlags_AllowDoubleClick) &&
            ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
            mStatus = mLoader.Load(entry.path()) ? "" : "Failed to load!";
        }
    }
    ImGui::End();
}

} // namespace Debug
