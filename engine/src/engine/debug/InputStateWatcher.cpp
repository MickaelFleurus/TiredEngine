#include "engine/debug/InputStateWatcher.h"

#include <imgui.h>
#include <magic_enum/magic_enum.hpp>

#include "engine/input/Input.h"

namespace Debug {

void CInputStateWatcher::Render() {
    if (ImGui::Begin(GetName(), &mVisible) &&
        ImGui::BeginTable("Buttons", 2,
                          ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
        for (const auto button : magic_enum::enum_values<Input::EButton>()) {
            if (button == Input::EButton::Count) {
                continue;
            }
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(magic_enum::enum_name(button).data());
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(
                magic_enum::enum_name(mInput.GetState(button)).data());
        }
        ImGui::EndTable();
    }
    ImGui::End();
}

} // namespace Debug
