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

CEntityPanel::CEntityPanel(const Core::CEntityManager& entities,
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
    ImGui::TextUnformatted(mEntities.GetName(entity).GetName().c_str());
    ImGui::TextDisabled("id %u, generation %u", entity.id, entity.generation);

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

} // namespace Debug
