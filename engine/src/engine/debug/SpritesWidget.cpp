#include "engine/debug/SpritesWidget.h"

#include <algorithm>

#include <imgui.h>
#include <imgui_stdlib.h>

#include "engine/debug/Editor.h"
#include "engine/renderer/SpriteManager.h"

namespace Debug {

void CSpritesWidget::Render() {
    if (!ImGui::Begin(GetName(), &mVisible)) {
        ImGui::End();
        return;
    }
    ImGui::InputText("Filter", &mFilter);

    int visibleCount = 0;
    constexpr ImGuiTableFlags kFlags = ImGuiTableFlags_BordersInnerV |
                                       ImGuiTableFlags_RowBg |
                                       ImGuiTableFlags_ScrollY;
    if (ImGui::BeginTable("SpriteList", 2, kFlags)) {
        ImGui::TableSetupColumn("Preview", ImGuiTableColumnFlags_WidthFixed,
                                84.0f);
        ImGui::TableSetupColumn("Sprite", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableHeadersRow();

        for (const auto& [name, sprite] : mSprites.GetSprites()) {
            if (!mFilter.empty() && name.find(mFilter) == std::string::npos) {
                continue;
            }
            ++visibleCount;
            ImGui::TableNextRow();
            ImGui::PushID(name.c_str());

            ImGui::TableSetColumnIndex(0);
            if (sprite.pixelSize.x > 0.0f && sprite.pixelSize.y > 0.0f) {
                const float scale = std::min(72.0f / sprite.pixelSize.x,
                                             72.0f / sprite.pixelSize.y);
                ImGui::Image(mPreviews.Get(sprite.textureIndex),
                             ImVec2(sprite.pixelSize.x * scale,
                                    sprite.pixelSize.y * scale),
                             ImVec2(sprite.uvMin.x, sprite.uvMin.y),
                             ImVec2(sprite.uvMax.x, sprite.uvMax.y));
            }
            ImGui::TableSetColumnIndex(1);
            ImGui::TextUnformatted(name.c_str());
            ImGui::TextDisabled("%.0f x %.0f px  |  texture #%u",
                                sprite.pixelSize.x, sprite.pixelSize.y,
                                sprite.textureIndex);
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    if (visibleCount == 0) {
        ImGui::TextDisabled(mFilter.empty() ? "No sprites are loaded."
                                            : "No sprites match the filter.");
    }
    ImGui::End();
}

} // namespace Debug
