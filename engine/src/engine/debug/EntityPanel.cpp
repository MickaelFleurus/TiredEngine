#include "engine/debug/EntityPanel.h"

#include <algorithm>
#include <fstream>

#include <imgui.h>
#include <imgui_stdlib.h>

#include "engine/component/ComponentManager2.h"
#include "engine/component/TransformAnimatorComponent.h"
#include "engine/component/TransformComponent.h"
#include "engine/component/UiComponents.h"
#include "engine/core/Animation.h"
#include "engine/core/EntityManager.h"
#include "engine/debug/ComponentEditors.h"
#include "engine/font/FontHandler.h"
#include "engine/renderer/SpriteManager.h"
#include "engine/utils/FileHandler.h"

namespace {

template <typename T, typename EditFn>
bool EditComponent(Component::CManager& components, Core::SEntity entity,
                   const char* label, bool removable, EditFn&& edit) {
    auto& pool = components.GetPool<T>();
    if (!pool.Has(entity) ||
        !ImGui::CollapsingHeader(label, ImGuiTreeNodeFlags_DefaultOpen)) {
        return false;
    }
    T copy = pool.Get(entity);
    ImGui::PushID(label);
    const bool changed = edit(copy);
    const bool remove = removable && ImGui::SmallButton("Remove");
    ImGui::PopID();
    if (remove) {
        pool.Remove(entity);
    } else if (changed) {
        pool.Update(entity, [&copy](T& value) { value = copy; });
    }
    return remove;
}

} // namespace

namespace Debug {

CEntityPanel::CEntityPanel(Core::CEntityManager& entities,
                           Component::CManager& components,
                           const Renderer::CSpriteManager& sprites,
                           Core::CTransformClipLibrary& transformClips,
                           Font::CFontHandler& fonts,
                           const Utils::CFileHandler& fileHandler,
                           const std::vector<Core::SAnimationEvent>& events)
    : mEntities(entities)
    , mComponents(components)
    , mSprites(sprites)
    , mTransformClips(transformClips)
    , mFonts(fonts)
    , mFileHandler(fileHandler)
    , mAnimationEvents(events) {
}

std::vector<std::string> CEntityPanel::GetSpriteNames() const {
    std::vector<std::string> names;
    for (const auto& sprite : mSprites.GetLoadedSprites()) {
        names.push_back(sprite.atlasName + "/" + sprite.spriteName);
    }
    std::ranges::sort(names);
    return names;
}

void CEntityPanel::DrawTransformAnimator(Core::SEntity entity) {
    const auto clipNames = mTransformClips.GetNames();
    EditComponent<Component::STransformAnimator>(
        mComponents, entity, "Transform animator", true,
        [&](Component::STransformAnimator& animator) {
            bool changed = PickId("Clip", animator.clip, clipNames);
            ImGui::SetNextItemWidth(160.0f);
            ImGui::InputTextWithHint("##NewClip", "new clip name",
                                     &mNewClipName);
            ImGui::SameLine();
            if (ImGui::Button("New clip") && !mNewClipName.empty()) {
                animator.clip = CStringId{mNewClipName};
                mTransformClips.Add(animator.clip, {});
                mDirtyClips.insert(animator.clip);
                mNewClipName.clear();
                changed = true;
            }
            if (changed) {
                Core::Restart(animator.playback);
            }

            Core::STransformClip* clip = mTransformClips.Find(animator.clip);
            if (!clip) {
                ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.3f, 1.0f),
                                   "Unknown clip");
                return changed;
            }
            const float duration = Core::GetDuration(clip->tracks);
            changed |= EditPlayback(animator.playback, duration);

            ImGui::SeparatorText("Clip keys");
            ImGui::SetItemTooltip("Shared by every entity using this clip");
            const float time = Core::GetSampleTime(animator.playback, duration);
            if (EditClip(*clip, time)) {
                mDirtyClips.insert(animator.clip);
            }
            const bool dirty = mDirtyClips.contains(animator.clip);
            ImGui::BeginDisabled(!dirty);
            if (ImGui::Button(dirty ? "Save clip *" : "Save clip")) {
                SaveClip(animator.clip);
            }
            ImGui::EndDisabled();
            return changed;
        });
}

void CEntityPanel::SaveClip(CStringId name) {
    const auto* clip = mTransformClips.Find(name);
    if (!clip) {
        return;
    }
    const auto runtimePath =
        mTransformClips.GetFolder() / (name.GetName() + ".json");
    const auto sourcePath = mFileHandler.ResolveSourceAssetPath(runtimePath);
    const std::string text = Core::SerializeTransformClip(*clip).dump(4) + "\n";
    for (const auto& path : {sourcePath, runtimePath}) {
        std::ofstream output(path);
        output << text;
    }
    mDirtyClips.erase(name);
}

std::vector<std::string> CEntityPanel::GetAnimationNames() const {
    auto names = mSprites.GetAnimations().GetNames();
    std::ranges::sort(names);
    return names;
}

std::vector<std::string> CEntityPanel::GetFontNames() const {
    std::vector<std::string> names;
    for (std::size_t id = 0; const auto police = mFonts.GetPolice(id); ++id) {
        names.push_back(police->get().GetName());
    }
    return names;
}

void CEntityPanel::Draw() {
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(
        ImVec2(viewport->WorkPos.x + viewport->WorkSize.x - 10.0f,
               viewport->WorkPos.y + 230.0f),
        ImGuiCond_FirstUseEver, ImVec2(1.0f, 0.0f));
    ImGui::SetNextWindowSize(ImVec2(360.0f, 560.0f), ImGuiCond_FirstUseEver);
    RecordEvents();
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
        if (mFilter.empty()) {
            DrawTree(entities);
        } else {
            for (const auto entity : entities) {
                const auto& name = mEntities.GetName(entity).GetName();
                if (name.find(mFilter) != std::string::npos) {
                    DrawNode(entity, {});
                }
            }
        }
    }
    ImGui::EndChild();
    if (ImGui::BeginDragDropTarget()) {
        if (const auto* payload = ImGui::AcceptDragDropPayload("ENTITY")) {
            SetParent(*static_cast<const Core::SEntity*>(payload->Data),
                      std::nullopt);
        }
        ImGui::EndDragDropTarget();
    }
}

void CEntityPanel::DrawInspector(Core::SEntity entity) {
    DrawName(entity);
    ImGui::TextDisabled("id %u, generation %u", entity.id, entity.generation);
    ImGui::SameLine();
    DrawDelete(entity);
    if (!mEntities.IsAlive(entity)) {
        return;
    }

    DrawParent(entity);

    const auto fonts = GetFontNames();
    const auto sprites = GetSpriteNames();
    EditComponent<Component::SLocalTransform>(mComponents, entity, "Transform",
                                              false, EditTransform);
    DrawTransformAnimator(entity);
    EditComponent<Component::SText>(
        mComponents, entity, "Text", true,
        [&fonts](Component::SText& text) { return EditText(text, fonts); });
    EditComponent<Component::SSprite>(mComponents, entity, "Sprite", true,
                                      [&sprites](Component::SSprite& sprite) {
                                          return EditSprite(sprite, sprites);
                                      });
    const auto& library = mSprites.GetAnimations();
    const auto animations = GetAnimationNames();
    EditComponent<Component::SSpriteAnimator>(
        mComponents, entity, "Animator", true,
        [&](Component::SSpriteAnimator& animator) {
            return EditAnimator(animator, library, animations);
        });
    DrawEventLog(entity);

    ImGui::Separator();
    DrawAddComponent(entity, fonts, sprites);
}

void CEntityPanel::RecordEvents() {
    if (mEventLogOwner != mSelected) {
        mEventLog.clear();
        mEventLogOwner = mSelected;
    }
    if (!mSelected) {
        return;
    }
    for (const auto& event : mAnimationEvents) {
        if (event.entity != *mSelected) {
            continue;
        }
        std::string text = event.name.GetName();
        if (!event.data.is_null()) {
            text += " " + event.data.dump();
        }
        mEventLog.push_front({ImGui::GetTime(), std::move(text)});
        if (mEventLog.size() > 8) {
            mEventLog.pop_back();
        }
    }
}

void CEntityPanel::DrawEventLog(Core::SEntity entity) {
    const bool animated =
        mComponents.GetPool<Component::SSpriteAnimator>().Has(entity) ||
        mComponents.GetPool<Component::STransformAnimator>().Has(entity);
    if (!animated || !ImGui::CollapsingHeader("Animation events")) {
        return;
    }
    if (mEventLog.empty()) {
        ImGui::TextDisabled("No events yet");
    }
    const double now = ImGui::GetTime();
    for (const auto& [time, name] : mEventLog) {
        ImGui::Text("%.1fs ago  %s", now - time, name.c_str());
    }
}

void CEntityPanel::DrawAddComponent(Core::SEntity entity,
                                    const std::vector<std::string>& fonts,
                                    const std::vector<std::string>& sprites) {
    auto& texts = mComponents.GetPool<Component::SText>();
    auto& spritePool = mComponents.GetPool<Component::SSprite>();
    auto& animators = mComponents.GetPool<Component::SSpriteAnimator>();
    auto& transformAnimators =
        mComponents.GetPool<Component::STransformAnimator>();
    const bool hasVisual = spritePool.Has(entity) || animators.Has(entity);
    if (texts.Has(entity) && hasVisual && transformAnimators.Has(entity)) {
        return;
    }
    if (ImGui::Button("Add component")) {
        ImGui::OpenPopup("Add component");
    }
    if (ImGui::BeginPopup("Add component")) {
        if (!hasVisual && ImGui::MenuItem("Sprite")) {
            auto& sprite = spritePool.Create(entity);
            if (!sprites.empty()) {
                sprite.spriteName = sprites.front();
            }
            sprite.maintainAspectRatio = true;
        }
        if (!hasVisual && ImGui::MenuItem("Animator")) {
            const auto animations = GetAnimationNames();
            auto& animator = animators.Create(entity);
            if (!animations.empty()) {
                animator.animation = CStringId{animations.front()};
                const auto clips =
                    GetClipNames(mSprites.GetAnimations(), animator.animation);
                if (!clips.empty()) {
                    animator.clip = CStringId{clips.front()};
                }
            }
            animator.maintainAspectRatio = true;
        }
        if (!transformAnimators.Has(entity) &&
            ImGui::MenuItem("Transform animator")) {
            transformAnimators.Create(entity);
        }
        if (!texts.Has(entity) && ImGui::MenuItem("Text")) {
            auto& text = texts.Create(entity);
            text.content = "Text";
            text.fontSize = 32.0f;
            if (!fonts.empty()) {
                text.fontName = fonts.front();
            }
        }
        ImGui::EndPopup();
    }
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
