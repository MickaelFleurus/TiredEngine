#include "engine/debug/ComponentEditors.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <optional>

#include <glm/gtc/quaternion.hpp>
#include <imgui_stdlib.h>

#include "engine/component/TransformComponent.h"
#include "engine/component/UiComponents.h"

namespace Debug {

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

bool PickId(const char* label, CStringId& value,
            const std::vector<std::string>& options) {
    std::string name = value.GetName();
    if (!PickString(label, name, options)) {
        return false;
    }
    value = CStringId{name};
    return true;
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
        changed |=
            PickEnum("##ease", key.ease,
                     {Core::EEase::Linear, Core::EEase::Step, Core::EEase::In,
                      Core::EEase::Out, Core::EEase::InOut});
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
    const std::string add = std::format("Add key at {:.2f}s###AddKey", time);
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

std::optional<nlohmann::json> ParseEventData(const std::string& text) {
    if (text.empty()) {
        return nlohmann::json{};
    }
    auto parsed = nlohmann::json::parse(text, nullptr, false);
    if (!parsed.is_discarded()) {
        return parsed;
    }
    constexpr std::string_view kJsonStart = "{[\"-0123456789";
    if (kJsonStart.find(text.front()) != std::string_view::npos) {
        return std::nullopt;
    }
    return nlohmann::json(text);
}

bool EditClipEvents(std::vector<Core::SClipEvent>& events, float time) {
    const std::string header =
        std::format("Events ({})###Events", events.size());
    if (!ImGui::TreeNode(header.c_str())) {
        return false;
    }
    bool changed = false;
    std::optional<std::size_t> removed;
    for (std::size_t i = 0; i < events.size(); ++i) {
        auto& event = events[i];
        ImGui::PushID(static_cast<int>(i));
        ImGui::SetNextItemWidth(55.0f);
        changed |= ImGui::DragFloat("##time", &event.time, 0.01f, 0.0f, 3600.0f,
                                    "%.2fs");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(90.0f);
        std::string name = event.name.GetName();
        if (ImGui::InputTextWithHint("##name", "event name", &name)) {
            event.name = CStringId{name};
            changed = true;
        }
        ImGui::SameLine();
        ImGui::SetNextItemWidth(-ImGui::GetFrameHeightWithSpacing());
        std::string data = event.data.is_null() ? "" : event.data.dump();
        if (ImGui::InputTextWithHint("##data", "data", &data)) {
            if (const auto parsed = ParseEventData(data)) {
                event.data = *parsed;
                changed = true;
            }
        }
        ImGui::SetItemTooltip("Optional value sent with the event: a number, "
                              "a word, or any JSON such as {\"sound\": "
                              "\"boing\"}");
        ImGui::SameLine();
        if (ImGui::SmallButton("x")) {
            removed = i;
        }
        ImGui::PopID();
    }
    if (removed) {
        events.erase(events.begin() + static_cast<std::ptrdiff_t>(*removed));
        changed = true;
    }
    const std::string add =
        std::format("Add event at {:.2f}s###AddEvent", time);
    if (ImGui::SmallButton(add.c_str())) {
        events.push_back({time, CStringId{"event"}});
        changed = true;
    }
    ImGui::SetItemTooltip("Besides these, every animation reports \"looped\" "
                          "when a loop restarts and \"finished\" when a "
                          "once clip ends");
    if (changed) {
        std::ranges::stable_sort(events, {}, &Core::SClipEvent::time);
    }
    ImGui::TreePop();
    return changed;
}

bool EditClip(Core::STransformClip& clip, float time) {
    auto& tracks = clip.tracks;
    bool changed = EditTrack<glm::vec3>("Position", tracks.position, time,
                                        glm::vec3{0.0f}, [](glm::vec3& value) {
                                            return ImGui::DragFloat3(
                                                "##value", &value.x, 1.0f);
                                        });
    changed |= EditTrack<float>(
        "Rotation", tracks.rotation, time, 0.0f, [](float& value) {
            return ImGui::DragFloat("##value", &value, 0.5f, 0.0f, 0.0f,
                                    "%.1f deg");
        });
    changed |= EditTrack<glm::vec3>(
        "Scale", tracks.scale, time, glm::vec3{1.0f}, [](glm::vec3& value) {
            return ImGui::DragFloat3("##value", &value.x, 0.01f);
        });
    changed |= EditClipEvents(clip.events, time);
    return changed;
}

bool EditPlayback(Core::SPlayback& playback, float duration) {
    bool changed = false;
    if (PickEnum("Playback", playback.mode,
                 {Core::EPlayback::Once, Core::EPlayback::Loop,
                  Core::EPlayback::PingPong})) {
        Core::Restart(playback);
        changed = true;
    }
    changed |= ImGui::DragFloat("Speed", &playback.speed, 0.01f, -10.0f, 10.0f);
    if (ImGui::Button(playback.playing ? "Pause" : "Play")) {
        if (playback.finished) {
            Core::Restart(playback);
        } else {
            playback.playing = !playback.playing;
        }
        changed = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("Restart")) {
        Core::Restart(playback);
        changed = true;
    }
    float time = Core::GetSampleTime(playback, duration);
    if (ImGui::SliderFloat("Time", &time, 0.0f, std::max(duration, 0.01f),
                           "%.2fs")) {
        playback.time = time;
        playback.playing = false;
        playback.finished = false;
        changed = true;
    }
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

std::vector<std::string>
GetClipNames(const Core::CSpriteAnimationLibrary& library,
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
                  const Core::CSpriteAnimationLibrary& library,
                  const std::vector<std::string>& animations) {
    bool changed = false;
    if (PickId("Animation", animator.animation, animations)) {
        const auto clips = GetClipNames(library, animator.animation);
        animator.clip = clips.empty() ? CStringId{} : CStringId{clips.front()};
        Core::Restart(animator.playback);
        changed = true;
    }
    if (PickId("Clip", animator.clip,
               GetClipNames(library, animator.animation))) {
        Core::Restart(animator.playback);
        changed = true;
    }
    changed |= EditSpriteDisplay(animator);

    const auto* clip =
        Core::FindClip(library, animator.animation, animator.clip);
    if (!clip) {
        ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.3f, 1.0f),
                           "Unknown animation or clip");
        return changed;
    }
    changed |= EditPlayback(animator.playback, Core::GetDuration(*clip));
    ImGui::TextDisabled(
        "Frame %zu of %zu, %.1f fps",
        Core::GetFrameIndex(animator.playback, *clip) + 1, clip->frames.size(),
        clip->frameDuration > 0.0f ? 1.0f / clip->frameDuration : 0.0f);
    return changed;
}

} // namespace Debug
