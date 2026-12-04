#include "engine/debug/EntityPanel.h"

#include <algorithm>

#include <glm/gtc/quaternion.hpp>
#include <imgui.h>
#include <imgui_stdlib.h>

#include "engine/component/ComponentManager2.h"
#include "engine/component/TransformComponent.h"
#include "engine/component/UiComponents.h"
#include "engine/core/EntityManager.h"

namespace {

template <typename T, typename EditFn>
void EditComponent(Component::CManager& components, Core::SEntity entity,
                   const char* label, EditFn&& edit) {
    auto& pool = components.GetPool<T>();
    if (!pool.Has(entity) ||
        !ImGui::CollapsingHeader(label, ImGuiTreeNodeFlags_DefaultOpen)) {
        return;
    }
    T copy = pool.Get(entity);
    ImGui::PushID(label);
    const bool changed = edit(copy);
    ImGui::PopID();
    if (changed) {
        pool.Update(entity, [&copy](T& value) { value = copy; });
    }
}

bool EditTransform(Component::SLocalTransform& transform) {
    bool changed = ImGui::DragFloat3("Position", &transform.position.x, 1.0f);
    glm::vec3 euler = glm::degrees(glm::eulerAngles(transform.rotation));
    if (ImGui::DragFloat3("Rotation", &euler.x, 0.5f)) {
        transform.rotation = glm::quat(glm::radians(euler));
        changed = true;
    }
    changed |= ImGui::DragFloat3("Scale", &transform.scale.x, 0.01f);
    return changed;
}

bool EditText(Component::SText& text) {
    ImGui::TextUnformatted("Content");
    bool changed = ImGui::InputTextMultiline("##Content", &text.content,
                                             ImVec2(-FLT_MIN, 60.0f));
    changed |= ImGui::InputText("Font", &text.fontName);
    changed |= ImGui::DragFloat("Size", &text.fontSize, 0.5f, 1.0f, 512.0f);
    changed |= ImGui::ColorEdit4("Color", &text.color.x);
    changed |= ImGui::Checkbox("Animated", &text.isAnimated);
    return changed;
}

bool EditSprite(Component::SSprite& sprite) {
    bool changed = ImGui::InputText("Sprite", &sprite.spriteName);
    changed |= ImGui::DragFloat2("Size", &sprite.size.x, 1.0f, 0.0f, 8192.0f);
    changed |= ImGui::DragFloat2("Anchor", &sprite.anchor.x, 0.01f);
    changed |= ImGui::ColorEdit4("Color", &sprite.color.x);
    changed |=
        ImGui::Checkbox("Keep aspect ratio", &sprite.maintainAspectRatio);
    return changed;
}

} // namespace

namespace Debug {

CEntityPanel::CEntityPanel(Core::CEntityManager& entities,
                           Component::CManager& components)
    : mEntities(entities), mComponents(components) {
}

void CEntityPanel::Draw() {
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(
        ImVec2(viewport->WorkPos.x + viewport->WorkSize.x - 10.0f,
               viewport->WorkPos.y + 230.0f),
        ImGuiCond_FirstUseEver, ImVec2(1.0f, 0.0f));
    ImGui::SetNextWindowSize(ImVec2(360.0f, 560.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin(GetName(), &mVisible)) {
        DrawList();
        if (mSelected && mEntities.IsAlive(*mSelected)) {
            ImGui::Separator();
            DrawInspector(*mSelected);
        }
    }
    ImGui::End();
}

void CEntityPanel::DrawList() {
    if (ImGui::Button("New entity")) {
        mSelected = mEntities.Create(CStringId{"Entity"});
    }
    ImGui::SameLine();
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::InputTextWithHint("##Filter", "Filter", &mFilter);

    auto entities = mEntities.GetEntities();
    std::ranges::sort(entities, {}, [this](Core::SEntity entity) {
        return mEntities.GetName(entity).GetName();
    });

    if (ImGui::BeginChild("List", ImVec2(0.0f, 180.0f),
                          ImGuiChildFlags_Borders)) {
        for (const auto entity : entities) {
            const auto& name = mEntities.GetName(entity).GetName();
            if (!mFilter.empty() && name.find(mFilter) == std::string::npos) {
                continue;
            }
            ImGui::PushID(static_cast<int>(entity.id));
            if (ImGui::Selectable(name.c_str(), mSelected == entity)) {
                mSelected = entity;
            }
            ImGui::PopID();
        }
    }
    ImGui::EndChild();
}

void CEntityPanel::DrawInspector(Core::SEntity entity) {
    DrawName(entity);
    ImGui::TextDisabled("id %u, generation %u", entity.id, entity.generation);
    ImGui::SameLine();
    DrawDelete(entity);
    if (!mEntities.IsAlive(entity)) {
        return;
    }

    if (const auto& pool = mComponents.GetPool<Component::SHierarchy>();
        pool.Has(entity)) {
        const auto& parent = pool.Get(entity).parent;
        ImGui::TextDisabled("Parent: %s", parent.IsEmpty()
                                              ? "(none)"
                                              : parent.GetName().c_str());
    }

    EditComponent<Component::SLocalTransform>(mComponents, entity, "Transform",
                                              EditTransform);
    EditComponent<Component::SText>(mComponents, entity, "Text", EditText);
    EditComponent<Component::SSprite>(mComponents, entity, "Sprite",
                                      EditSprite);
}

void CEntityPanel::DrawName(Core::SEntity entity) {
    if (mNameBufferOwner != entity) {
        mNameBufferOwner = entity;
        mNameBuffer = mEntities.GetName(entity).GetName();
        mRenameFailed = false;
    }
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::InputText("##Name", &mNameBuffer,
                         ImGuiInputTextFlags_EnterReturnsTrue) ||
        ImGui::IsItemDeactivatedAfterEdit()) {
        if (mNameBuffer != mEntities.GetName(entity).GetName()) {
            Rename(entity, mNameBuffer);
        }
    }
    if (mRenameFailed) {
        ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.3f, 1.0f),
                           "Name is empty or already used");
    }
}

void CEntityPanel::DrawDelete(Core::SEntity entity) {
    if (ImGui::SmallButton("Delete")) {
        ImGui::OpenPopup("Delete entity");
    }
    if (ImGui::BeginPopup("Delete entity")) {
        ImGui::Text("Delete %s and its children?",
                    mEntities.GetName(entity).GetName().c_str());
        if (ImGui::Button("Delete")) {
            Delete(entity);
            mSelected.reset();
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel")) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

void CEntityPanel::Rename(Core::SEntity entity, const std::string& name) {
    const CStringId oldName = mEntities.GetName(entity);
    mRenameFailed = !mEntities.Rename(entity, name);
    if (mRenameFailed) {
        return;
    }
    const CStringId newName{name};
    auto& hierarchies = mComponents.GetPool<Component::SHierarchy>();
    for (const auto other : mEntities.GetEntities()) {
        if (!hierarchies.Has(other)) {
            continue;
        }
        hierarchies.Update(other, [&](Component::SHierarchy& hierarchy) {
            if (hierarchy.parent == oldName) {
                hierarchy.parent = newName;
            }
            std::ranges::replace(hierarchy.children, oldName, newName);
        });
    }
}

void CEntityPanel::Delete(Core::SEntity entity) {
    const CStringId name = mEntities.GetName(entity);
    auto& hierarchies = mComponents.GetPool<Component::SHierarchy>();
    for (const auto other : mEntities.GetEntities()) {
        if (other == entity || !mEntities.IsAlive(other) ||
            !hierarchies.Has(other)) {
            continue;
        }
        if (hierarchies.Get(other).parent == name) {
            Delete(other);
        } else {
            hierarchies.Update(other, [&](Component::SHierarchy& hierarchy) {
                std::erase(hierarchy.children, name);
            });
        }
    }
    mEntities.Destroy(entity);
}

} // namespace Debug
