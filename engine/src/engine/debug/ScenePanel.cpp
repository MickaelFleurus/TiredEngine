#include "engine/debug/ScenePanel.h"

#include <imgui.h>

#include "engine/scene/SceneLoader.h"

namespace Debug {

CScenePanel::CScenePanel(Scene::CSceneLoader& sceneLoader)
    : mSceneLoader(sceneLoader) {
}

void CScenePanel::Draw() {
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(
        ImVec2(viewport->WorkPos.x + viewport->WorkSize.x - 10.0f,
               viewport->WorkPos.y + 800.0f),
        ImGuiCond_FirstUseEver, ImVec2(1.0f, 0.0f));
    ImGui::SetNextWindowSize(ImVec2(360.0f, 0.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin(GetName(), &mVisible)) {
        const auto path = mSceneLoader.GetCurrentScenePath();
        if (path.empty()) {
            ImGui::TextDisabled("No scene loaded");
        } else {
            ImGui::TextUnformatted(path.filename().string().c_str());
            if (ImGui::Button("Save")) {
                mStatus = mSceneLoader.SaveCurrentScene() ? "Saved"
                                                           : "Save failed";
            }
            ImGui::SameLine();
            if (ImGui::Button("Reload")) {
                mSceneLoader.LoadSceneFromFile(path);
                mStatus = "Reloaded";
            }
            if (!mStatus.empty()) {
                ImGui::SameLine();
                ImGui::TextUnformatted(mStatus.c_str());
            }
        }
    }
    ImGui::End();
}

} // namespace Debug
