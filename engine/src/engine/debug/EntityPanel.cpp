#include "engine/debug/EntityPanel.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <span>
#include <unordered_map>
#include <unordered_set>

#include <glm/gtc/quaternion.hpp>
#include <imgui.h>
#include <imgui_stdlib.h>

#include "engine/component/ComponentManager2.h"
#include "engine/component/TransformAnimatorComponent.h"
#include "engine/component/TransformComponent.h"
#include "engine/component/UiComponents.h"
#include "engine/core/EntityManager.h"
#include "engine/core/SpriteAnimation.h"
#include "engine/core/TransformAnimatorSystem.h"
#include "engine/core/TransformSystem.h"
#include "engine/font/FontHandler.h"
#include "engine/renderer/SpriteManager.h"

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

bool PickString(const char* label, std::string& value,
                const std::vector<std::string>& options) {
    bool changed = false;
    if (ImGui::BeginCombo(label, value.c_str())) {
        for (const auto& option : options) {
            if (ImGui::Selectable(option.c_str(), option == value)) {
                value = option;
                changed = true;
            }
        }
        ImGui::EndCombo();
    }
    return changed;
}

bool EditTransform(Component::SLocalTransform& transform) {
    bool changed = ImGui::DragFloat2("Position", &transform.position.x, 1.0f);
    changed |= ImGui::DragFloat("Draw order", &transform.position.z, 0.1f);
    ImGui::SetItemTooltip("Higher values are drawn in front");
    glm::vec3 euler = glm::degrees(glm::eulerAngles(transform.rotation));
    if (ImGui::DragFloat3("Rotation", &euler.x, 0.5f)) {
        transform.rotation = glm::quat(glm::radians(euler));
        changed = true;
    }
    changed |= ImGui::DragFloat3("Scale", &transform.scale.x, 0.01f);
    return changed;
}

bool PickEase(Core::EEase& ease) {
    bool changed = false;
    if (ImGui::BeginCombo("##ease", Core::EaseName(ease).data())) {
        for (const auto option :
             {Core::EEase::Linear, Core::EEase::Step, Core::EEase::In,
              Core::EEase::Out, Core::EEase::InOut}) {
            if (ImGui::Selectable(Core::EaseName(option).data(),
                                  option == ease)) {
                ease = option;
                changed = true;
            }
        }
        ImGui::EndCombo();
    }
    return changed;
}

template <typename T, typename EditValue>
bool EditTrack(const char* label, Core::STrack<T>& track, float time,
               const T& emptyValue, EditValue editValue) {
    auto& keys = track.keys;
    const std::string header =
        std::format("{} ({} keys)###{}", label, keys.size(), label);
    if (!ImGui::TreeNode(header.c_str())) {
        return false;
    }
    bool smooth = track.curve == Core::ECurve::Smooth;
    bool changed = ImGui::Checkbox("Smooth curve", &smooth);
    ImGui::SetItemTooltip("Curve through the keys instead of straight lines "
                          "between them");
    track.curve = smooth ? Core::ECurve::Smooth : Core::ECurve::Linear;
    std::optional<std::size_t> removed;
    for (std::size_t i = 0; i < keys.size(); ++i) {
        auto& key = keys[i];
        ImGui::PushID(static_cast<int>(i));
        ImGui::SetNextItemWidth(55.0f);
        changed |= ImGui::DragFloat("##time", &key.time, 0.01f, 0.0f, 3600.0f,
                                    "%.2fs");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(150.0f);
        changed |= editValue(key.value);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(70.0f);
        changed |= PickEase(key.ease);
        ImGui::SetItemTooltip("Easing towards the next key");
        ImGui::SameLine();
        if (ImGui::SmallButton("x")) {
            removed = i;
        }
        ImGui::PopID();
    }
    if (removed) {
        keys.erase(keys.begin() + static_cast<std::ptrdiff_t>(*removed));
        changed = true;
    }
    const std::string add = std::format("Add key at {:.2f}s", time);
    if (ImGui::SmallButton(add.c_str()) &&
        std::ranges::none_of(keys, [time](const auto& key) {
            return std::abs(key.time - time) < 1e-3f;
        })) {
        const T value = Core::Sample(track, time).value_or(emptyValue);
        keys.push_back({time, value, Core::EEase::Linear});
        changed = true;
    }
    if (changed) {
        std::ranges::stable_sort(keys, {}, &Core::SKey<T>::time);
    }
    ImGui::TreePop();
    return changed;
}

bool EditClip(Core::STransformClip& clip, float time,
              const Component::SLocalTransform& rest) {
    bool changed = ImGui::Checkbox("Relative to rest pose", &clip.relative);
    ImGui::SetItemTooltip("Keys are offsets from the rest pose instead of "
                          "absolute values");
    const bool relative = clip.relative;
    auto& tracks = clip.tracks;
    changed |= EditTrack<glm::vec3>(
        "Position", tracks.position, time,
        relative ? glm::vec3{0.0f} : rest.position, [](glm::vec3& value) {
            return ImGui::DragFloat3("##value", &value.x, 1.0f);
        });
    changed |= EditTrack<float>(
        "Rotation", tracks.rotation, time,
        relative ? 0.0f : glm::degrees(glm::roll(rest.rotation)),
        [](float& value) {
            return ImGui::DragFloat("##value", &value, 0.5f, 0.0f, 0.0f,
                                    "%.1f deg");
        });
    changed |= EditTrack<glm::vec3>(
        "Scale", tracks.scale, time, relative ? glm::vec3{1.0f} : rest.scale,
        [](glm::vec3& value) {
            return ImGui::DragFloat3("##value", &value.x, 0.01f);
        });
    return changed;
}

bool PickClip(Component::STransformAnimator& animator,
              const std::vector<std::string>& clipNames) {
    constexpr const char* kInline = "(inline)";
    const std::string current =
        animator.clip.IsEmpty() ? kInline : animator.clip.GetName();
    bool changed = false;
    if (ImGui::BeginCombo("Clip", current.c_str())) {
        if (ImGui::Selectable(kInline, animator.clip.IsEmpty())) {
            animator.clip = CStringId{};
            changed = true;
        }
        for (const auto& name : clipNames) {
            if (ImGui::Selectable(name.c_str(), name == current)) {
                animator.clip = CStringId{name};
                changed = true;
            }
        }
        ImGui::EndCombo();
    }
    ImGui::SetItemTooltip("Shared clips are loaded from assets/motions");
    if (changed) {
        animator.time = 0.0f;
        animator.finished = false;
    }
    return changed;
}

bool EditTransformAnimator(Component::STransformAnimator& animator,
                           const Core::CTransformClipLibrary& clips,
                           const std::vector<std::string>& clipNames) {
    bool changed = PickClip(animator, clipNames);
    if (ImGui::BeginCombo("Playback",
                          Core::PlaybackName(animator.playback).data())) {
        for (const auto option : {Core::EPlayback::Once, Core::EPlayback::Loop,
                                  Core::EPlayback::PingPong}) {
            if (ImGui::Selectable(Core::PlaybackName(option).data(),
                                  option == animator.playback)) {
                animator.playback = option;
                animator.time = 0.0f;
                animator.finished = false;
                changed = true;
            }
        }
        ImGui::EndCombo();
    }
    changed |= ImGui::DragFloat("Speed", &animator.speed, 0.01f, -10.0f, 10.0f);

    const Core::STransformClip* clip = Core::ResolveClip(animator, clips);
    if (!clip) {
        ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.3f, 1.0f), "Unknown clip");
        return changed;
    }

    if (ImGui::Button(animator.playing ? "Pause" : "Play")) {
        if (!animator.playing && animator.finished) {
            animator.time = 0.0f;
            animator.finished = false;
        }
        animator.playing = !animator.playing;
        changed = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("Restart")) {
        animator.time = 0.0f;
        animator.finished = false;
        animator.playing = true;
        changed = true;
    }

    const float duration = Core::GetDuration(clip->tracks);
    float time =
        Core::GetSampleTime(animator.playback, animator.time, duration);
    if (ImGui::SliderFloat("Time", &time, 0.0f, std::max(duration, 0.01f),
                           "%.2fs")) {
        animator.time = time;
        animator.playing = false;
        animator.finished = false;
        changed = true;
    }

    const auto& rest = animator.rest.value_or(Component::SLocalTransform{});
    if (animator.clip.IsEmpty()) {
        changed |= EditClip(animator.inlineClip, time, rest);
        return changed;
    }
    ImGui::TextDisabled("Shared clip, edit assets/motions/%s.json",
                        animator.clip.GetName().c_str());
    if (ImGui::SmallButton("Copy to inline")) {
        animator.inlineClip = *clip;
        animator.clip = CStringId{};
        changed = true;
    }
    ImGui::SetItemTooltip("Make an editable copy of this clip for this "
                          "entity only");
    auto preview = *clip;
    ImGui::BeginDisabled();
    EditClip(preview, time, rest);
    ImGui::EndDisabled();
    return changed;
}

bool EditText(Component::SText& text, const std::vector<std::string>& fonts) {
    ImGui::TextUnformatted("Content");
    bool changed = ImGui::InputTextMultiline("##Content", &text.content,
                                             ImVec2(-FLT_MIN, 60.0f));
    changed |= PickString("Font", text.fontName, fonts);
    changed |= ImGui::DragFloat("Size", &text.fontSize, 0.5f, 1.0f, 512.0f);
    changed |= ImGui::ColorEdit4("Color", &text.color.x);
    changed |= ImGui::Checkbox("Animated", &text.isAnimated);
    return changed;
}

bool EditSpriteDisplay(Component::SSpriteDisplay& sprite) {
    bool changed =
        ImGui::DragFloat2("Size", &sprite.size.x, 1.0f, 0.0f, 8192.0f);
    changed |= ImGui::DragFloat2("Anchor", &sprite.anchor.x, 0.01f);
    changed |= ImGui::ColorEdit4("Color", &sprite.color.x);
    changed |=
        ImGui::Checkbox("Keep aspect ratio", &sprite.maintainAspectRatio);
    return changed;
}

bool EditSprite(Component::SSprite& sprite,
                const std::vector<std::string>& sprites) {
    bool changed = PickString("Sprite", sprite.spriteName, sprites);
    changed |= EditSpriteDisplay(sprite);
    return changed;
}

bool PickId(const char* label, CStringId& value,
            const std::vector<std::string>& options) {
    std::string name = value.GetName();
    if (!PickString(label, name, options)) {
        return false;
    }
    value = CStringId{name};
    return true;
}

std::vector<std::string> GetClipNames(const Core::CAnimationLibrary& library,
                                      CStringId animation) {
    std::vector<std::string> names;
    if (const auto* found = library.Find(animation)) {
        for (const auto& [clip, data] : found->clips) {
            names.push_back(clip.GetName());
        }
    }
    std::ranges::sort(names);
    return names;
}

bool EditAnimator(Component::SSpriteAnimator& animator,
                  const Core::CAnimationLibrary& library,
                  const std::vector<std::string>& animations) {
    bool changed = false;
    if (PickId("Animation", animator.animation, animations)) {
        const auto clips = GetClipNames(library, animator.animation);
        animator.clip = clips.empty() ? CStringId{} : CStringId{clips.front()};
        animator.time = 0.0f;
        animator.frame = 0;
        animator.finished = false;
        changed = true;
    }
    if (PickId("Clip", animator.clip,
               GetClipNames(library, animator.animation))) {
        animator.time = 0.0f;
        animator.frame = 0;
        animator.finished = false;
        changed = true;
    }
    changed |= ImGui::DragFloat("Speed", &animator.speed, 0.01f, -10.0f, 10.0f);
    changed |= EditSpriteDisplay(animator);

    const auto* clip = library.FindClip(animator.animation, animator.clip);
    if (!clip) {
        ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.3f, 1.0f),
                           "Unknown animation or clip");
        return changed;
    }
    if (ImGui::Button(animator.playing ? "Pause" : "Play")) {
        if (!animator.playing && animator.finished) {
            animator.time = 0.0f;
            animator.frame = 0;
            animator.finished = false;
        }
        animator.playing = !animator.playing;
        changed = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("Restart")) {
        animator.time = 0.0f;
        animator.frame = 0;
        animator.finished = false;
        animator.playing = true;
        changed = true;
    }
    ImGui::SameLine();
    ImGui::TextDisabled("%s, %.1f fps", clip->loop ? "loop" : "once",
                        clip->frameDuration > 0.0f ? 1.0f / clip->frameDuration
                                                   : 0.0f);

    int frame = static_cast<int>(animator.frame);
    if (ImGui::SliderInt("Frame", &frame, 0,
                         static_cast<int>(clip->frames.size()) - 1)) {
        animator.frame = static_cast<std::size_t>(frame);
        animator.time = clip->frameDuration * static_cast<float>(frame);
        animator.playing = false;
        animator.finished = false;
        changed = true;
    }
    return changed;
}

} // namespace

namespace Debug {

CEntityPanel::CEntityPanel(Core::CEntityManager& entities,
                           Component::CManager& components,
                           const Renderer::CSpriteManager& sprites,
                           const Core::CTransformClipLibrary& transformClips,
                           Font::CFontHandler& fonts)
    : mEntities(entities)
    , mComponents(components)
    , mSprites(sprites)
    , mTransformClips(transformClips)
    , mFonts(fonts) {
}

std::vector<std::string> CEntityPanel::GetSpriteNames() const {
    std::vector<std::string> names;
    for (const auto& sprite : mSprites.GetLoadedSprites()) {
        names.push_back(sprite.atlasName + "/" + sprite.spriteName);
    }
    std::ranges::sort(names);
    return names;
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
    auto& transformAnimators =
        mComponents.GetPool<Component::STransformAnimator>();
    if (transformAnimators.Has(entity) && transformAnimators.Get(entity).rest) {
        EditComponent<Component::STransformAnimator>(
            mComponents, entity, "Transform (rest pose)", false,
            [](Component::STransformAnimator& animator) {
                return EditTransform(*animator.rest);
            });
    } else {
        EditComponent<Component::SLocalTransform>(
            mComponents, entity, "Transform", false, EditTransform);
    }
    const auto rest = transformAnimators.Has(entity)
                          ? transformAnimators.Get(entity).rest
                          : std::nullopt;
    const auto clipNames = mTransformClips.GetNames();
    if (EditComponent<Component::STransformAnimator>(
            mComponents, entity, "Transform animator", true,
            [&](Component::STransformAnimator& animator) {
                return EditTransformAnimator(animator, mTransformClips,
                                             clipNames);
            }) &&
        rest) {
        mComponents.GetPool<Component::SLocalTransform>().Update(
            entity,
            [&rest](Component::SLocalTransform& local) { local = *rest; });
    }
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

    ImGui::Separator();
    DrawAddComponent(entity, fonts, sprites);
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
    Component::SWorldTransform oldParentWorld{};
    if (const auto oldParent = GetParent(entity);
        oldParent && worlds.Has(*oldParent)) {
        oldParentWorld = worlds.Get(*oldParent);
    }

    if (const auto oldParent = GetParent(entity);
        oldParent && hierarchies.Has(*oldParent)) {
        hierarchies.Update(*oldParent, [&](Component::SHierarchy& hierarchy) {
            std::erase(hierarchy.children, name);
        });
    }

    const Component::SWorldTransform world =
        worlds.Has(entity) ? worlds.Get(entity) : Component::SWorldTransform{};
    Component::SWorldTransform parentWorld{};
    if (newParent) {
        if (worlds.Has(*newParent)) {
            parentWorld = worlds.Get(*newParent);
        }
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

    const glm::quat inverseRotation = glm::inverse(parentWorld.rotation);
    glm::vec3 parentScale = parentWorld.scale;
    for (int axis = 0; axis < 3; ++axis) {
        if (std::abs(parentScale[axis]) < 1e-6f) {
            parentScale[axis] = 1e-6f;
        }
    }
    auto& locals = mComponents.GetPool<Component::SLocalTransform>();
    if (!locals.Has(entity)) {
        return;
    }
    const auto toLocal = [&](const Component::SWorldTransform& transform) {
        Component::SLocalTransform local;
        local.position = inverseRotation *
                         (transform.position - parentWorld.position) /
                         parentScale;
        local.rotation = inverseRotation * transform.rotation;
        local.scale = transform.scale / parentScale;
        return local;
    };
    locals.Update(entity, [&](Component::SLocalTransform& local) {
        local = toLocal(world);
    });
    auto& transformAnimators =
        mComponents.GetPool<Component::STransformAnimator>();
    if (transformAnimators.Has(entity) && transformAnimators.Get(entity).rest) {
        transformAnimators.Update(
            entity, [&](Component::STransformAnimator& animator) {
                animator.rest = toLocal(
                    Core::ComposeTransform(oldParentWorld, *animator.rest));
            });
    }
    if (worlds.Has(entity)) {
        worlds.Update(
            entity, [&](Component::SWorldTransform& value) { value = world; });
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
