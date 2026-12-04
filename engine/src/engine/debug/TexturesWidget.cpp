#include "engine/debug/TexturesWidget.h"

#include <algorithm>

#include <imgui.h>

#include "engine/debug/Editor.h"
#include "engine/renderer/TextureManager.h"

namespace Debug {

void CTexturesWidget::Render() {
    if (ImGui::Begin(GetName(), &mVisible)) {
        const auto& textures = mPreviews.GetTextures().GetTextures();
        if (textures.empty()) {
            ImGui::TextDisabled("No textures are loaded.");
        }
        for (uint32_t index = 0; index < textures.size(); ++index) {
            const auto& texture = textures[index];
            ImGui::PushID(static_cast<int>(index));
            ImGui::TextUnformatted(texture.name.c_str());
            ImGui::SameLine();
            ImGui::TextDisabled("%u x %u  |  #%u", texture.width,
                                texture.height, index);
            const float scale = std::min(
                1.0f, ImGui::GetContentRegionAvail().x / texture.width);
            ImGui::Image(mPreviews.Get(index),
                         ImVec2(texture.width * scale, texture.height * scale));
            ImGui::Separator();
            ImGui::PopID();
        }
    }
    ImGui::End();
}

} // namespace Debug
