#include <algorithm>
#include <cmath>
#include <span>
#include <unordered_map>

#include <glm/gtc/quaternion.hpp>
#include <imgui.h>

#include "engine/component/ComponentManager2.h"
#include "engine/component/TransformComponent.h"
#include "engine/component/UiComponents.h"
#include "engine/core/EntityManager.h"
#include "engine/core/TransformSystem.h"
#include "engine/debug/EntityPanel.h"

namespace Debug {

void CEntityPanel::DrawTree(const std::vector<Core::SEntity>& entities) {
    std::unordered_map<uint32_t, std::vector<Core::SEntity>> children;
    std::vector<Core::SEntity> roots;
    for (const auto entity : entities) {
        if (const auto parent = GetParent(entity)) {
            children[parent->id].push_back(entity);
        } else {
            roots.push_back(entity);
        }
    }

    std::unordered_set<uint32_t> drawn;
    const auto draw = [&, panel = this](this const auto& self,
                                        Core::SEntity entity) -> void {
        if (!drawn.insert(entity.id).second) {
            return;
        }
        const auto it = children.find(entity.id);
        const std::span<const Core::SEntity> kids =
            it != children.end() ? std::span<const Core::SEntity>(it->second)
                                 : std::span<const Core::SEntity>();
        if (panel->DrawNode(entity, kids)) {
            for (const auto child : kids) {
                self(child);
            }
            ImGui::TreePop();
        }
    };
    for (const auto root : roots) {
        draw(root);
    }
    for (const auto entity : entities) {
        draw(entity);
    }
}

bool CEntityPanel::DrawNode(Core::SEntity entity,
                            std::span<const Core::SEntity> children) {
    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow |
                               ImGuiTreeNodeFlags_DefaultOpen |
                               ImGuiTreeNodeFlags_SpanAvailWidth;
    if (children.empty()) {
        flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
    }
    if (mSelected == entity) {
        flags |= ImGuiTreeNodeFlags_Selected;
    }
    ImGui::PushID(static_cast<int>(entity.id));
    const bool open = ImGui::TreeNodeEx(
        "##Node", flags, "%s", mEntities.GetName(entity).GetName().c_str());
    if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen()) {
        mSelected = entity;
    }
    if (ImGui::BeginDragDropSource()) {
        ImGui::SetDragDropPayload("ENTITY", &entity, sizeof(entity));
        ImGui::TextUnformatted(mEntities.GetName(entity).GetName().c_str());
        ImGui::EndDragDropSource();
    }
    if (ImGui::BeginDragDropTarget()) {
        if (const auto* payload = ImGui::AcceptDragDropPayload("ENTITY")) {
            SetParent(*static_cast<const Core::SEntity*>(payload->Data),
                      entity);
        }
        ImGui::EndDragDropTarget();
    }
    ImGui::PopID();
    return open && !children.empty();
}

void CEntityPanel::DrawParent(Core::SEntity entity) {
    const auto parent = GetParent(entity);
    const std::string current =
        parent ? mEntities.GetName(*parent).GetName() : "(none)";
    if (ImGui::BeginCombo("Parent", current.c_str())) {
        if (ImGui::Selectable("(none)", !parent)) {
            SetParent(entity, std::nullopt);
        }
        auto candidates = mEntities.GetEntities();
        std::ranges::sort(candidates, {}, [this](Core::SEntity candidate) {
            return mEntities.GetName(candidate).GetName();
        });
        for (const auto candidate : candidates) {
            if (IsSelfOrDescendant(candidate, entity)) {
                continue;
            }
            ImGui::PushID(static_cast<int>(candidate.id));
            if (ImGui::Selectable(
                    mEntities.GetName(candidate).GetName().c_str(),
                    parent == candidate)) {
                SetParent(entity, candidate);
            }
            ImGui::PopID();
        }
        ImGui::EndCombo();
    }
    if (parent) {
        const auto& world =
            mComponents.GetPool<Component::SWorldTransform>().Get(entity);
        ImGui::TextDisabled("World position %.1f, %.1f, draw order %.1f",
                            world.position.x, world.position.y,
                            world.position.z);
    }
}

std::optional<Core::SEntity> CEntityPanel::GetParent(Core::SEntity entity) {
    auto& hierarchies = mComponents.GetPool<Component::SHierarchy>();
    if (!hierarchies.Has(entity)) {
        return std::nullopt;
    }
    const auto& name = hierarchies.Get(entity).parent;
    if (name.IsEmpty()) {
        return std::nullopt;
    }
    const auto parent = mEntities.GetEntity(name);
    if (!parent || *parent == entity) {
        return std::nullopt;
    }
    return parent;
}

bool CEntityPanel::IsSelfOrDescendant(Core::SEntity candidate,
                                      Core::SEntity ancestor) {
    std::unordered_set<uint32_t> visited;
    for (std::optional<Core::SEntity> current = candidate; current;
         current = GetParent(*current)) {
        if (*current == ancestor) {
            return true;
        }
        if (!visited.insert(current->id).second) {
            return false;
        }
    }
    return false;
}

void CEntityPanel::SetParent(Core::SEntity entity,
                             std::optional<Core::SEntity> newParent) {
    if (!mEntities.IsAlive(entity) || GetParent(entity) == newParent ||
        (newParent && IsSelfOrDescendant(*newParent, entity))) {
        return;
    }
    const CStringId name = mEntities.GetName(entity);
    auto& hierarchies = mComponents.GetPool<Component::SHierarchy>();
    auto& worlds = mComponents.GetPool<Component::SWorldTransform>();
    const auto worldOf = [&](std::optional<Core::SEntity> parent) {
        return parent && worlds.Has(*parent) ? worlds.Get(*parent)
                                             : Component::SWorldTransform{};
    };
    const auto oldParent = GetParent(entity);
    const Component::SWorldTransform oldParentWorld = worldOf(oldParent);
    const Component::SWorldTransform parentWorld = worldOf(newParent);

    if (oldParent && hierarchies.Has(*oldParent)) {
        hierarchies.Update(*oldParent, [&](Component::SHierarchy& hierarchy) {
            std::erase(hierarchy.children, name);
        });
    }
    if (newParent) {
        if (!hierarchies.Has(*newParent)) {
            hierarchies.Create(*newParent);
        }
        hierarchies.Update(*newParent, [&](Component::SHierarchy& hierarchy) {
            hierarchy.children.push_back(name);
        });
    }
    if (!hierarchies.Has(entity)) {
        hierarchies.Create(entity);
    }
    hierarchies.Update(entity, [&](Component::SHierarchy& hierarchy) {
        hierarchy.parent =
            newParent ? mEntities.GetName(*newParent) : CStringId{};
    });

    auto& locals = mComponents.GetPool<Component::SLocalTransform>();
    if (!locals.Has(entity)) {
        return;
    }
    const auto placed =
        Core::ComposeTransform(oldParentWorld, locals.Get(entity));
    const glm::quat inverseRotation = glm::inverse(parentWorld.rotation);
    glm::vec3 parentScale = parentWorld.scale;
    for (int axis = 0; axis < 3; ++axis) {
        if (std::abs(parentScale[axis]) < 1e-6f) {
            parentScale[axis] = 1e-6f;
        }
    }
    locals.Update(entity, [&](Component::SLocalTransform& local) {
        local.position = inverseRotation *
                         (placed.position - parentWorld.position) / parentScale;
        local.rotation = inverseRotation * placed.rotation;
        local.scale = placed.scale / parentScale;
    });
}

} // namespace Debug
