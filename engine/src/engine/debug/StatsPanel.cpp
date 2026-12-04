#include "engine/debug/StatsPanel.h"

#include <algorithm>
#include <numeric>

#include <imgui.h>

#include "engine/component/ComponentManager2.h"
#include "engine/component/UiComponents.h"
#include "engine/core/EntityManager.h"

namespace Debug {

CStatsPanel::CStatsPanel(const Core::CEntityManager& entities,
                         Component::CManager& components)
    : mEntities(entities), mComponents(components) {
}

void CStatsPanel::Draw() {
    const float frameMs = ImGui::GetIO().DeltaTime * 1000.0f;
    mFrameTimes[mNextFrame] = frameMs;
    mNextFrame = (mNextFrame + 1) % mFrameTimes.size();

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(
        ImVec2(viewport->WorkPos.x + viewport->WorkSize.x - 10.0f,
               viewport->WorkPos.y + 10.0f),
        ImGuiCond_FirstUseEver, ImVec2(1.0f, 0.0f));
    ImGui::SetNextWindowSize(ImVec2(360.0f, 210.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin(GetName(), &mVisible)) {
        const auto [minIt, maxIt] = std::ranges::minmax_element(mFrameTimes);
        const float average =
            std::accumulate(mFrameTimes.begin(), mFrameTimes.end(), 0.0f) /
            mFrameTimes.size();

        ImGui::Text("%.0f FPS", ImGui::GetIO().Framerate);
        ImGui::Text("Frame: %.2f ms (min %.2f, max %.2f)", average, *minIt,
                    *maxIt);
        ImGui::PlotLines("##FrameTimes", mFrameTimes.data(),
                         static_cast<int>(mFrameTimes.size()),
                         static_cast<int>(mNextFrame), nullptr, 0.0f,
                         std::max(*maxIt, 1.0f) * 1.2f, ImVec2(-1.0f, 60.0f));

        ImGui::SeparatorText("World");
        ImGui::Text("Entities: %zu", mEntities.GetEntities().size());
        ImGui::Text("Sprites: %zu",
                    mComponents.GetPool<Component::SSprite>().Size());
        ImGui::Text("Texts: %zu",
                    mComponents.GetPool<Component::SText>().Size());
    }
    ImGui::End();
}

} // namespace Debug
