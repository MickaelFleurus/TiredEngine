#pragma once
#include <initializer_list>
#include <string>
#include <vector>

#include <imgui.h>

#include "engine/core/Animation.h"
#include "engine/utils/StringId.h"

namespace Component {
struct SSprite;
struct SSpriteAnimator;
struct SSpriteDisplay;
struct SText;
} // namespace Component

namespace Debug {
bool PickString(const char* label, std::string& value,
                const std::vector<std::string>& options);
bool PickId(const char* label, CStringId& value,
            const std::vector<std::string>& options);

template <typename Enum>
bool PickEnum(const char* label, Enum& value,
              std::initializer_list<Enum> options) {
    bool changed = false;
    if (ImGui::BeginCombo(label, Core::EnumName(value).c_str())) {
        for (const auto option : options) {
            if (ImGui::Selectable(Core::EnumName(option).c_str(),
                                  option == value)) {
                value = option;
                changed = true;
            }
        }
        ImGui::EndCombo();
    }
    return changed;
}

bool EditTransform(Component::SLocalTransform& transform);
bool EditPlayback(Core::SPlayback& playback, float duration);
bool EditClip(Core::STransformClip& clip, float time);
bool EditSpriteDisplay(Component::SSpriteDisplay& sprite);
bool EditSprite(Component::SSprite& sprite,
                const std::vector<std::string>& sprites);
std::vector<std::string>
GetClipNames(const Core::CSpriteAnimationLibrary& library, CStringId animation);
bool EditAnimator(Component::SSpriteAnimator& animator,
                  const Core::CSpriteAnimationLibrary& library,
                  const std::vector<std::string>& animations);
bool EditText(Component::SText& text, const std::vector<std::string>& fonts);
} // namespace Debug
