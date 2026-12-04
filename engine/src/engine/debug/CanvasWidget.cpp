#include "engine/debug/CanvasWidget.h"

#include <imgui.h>

#include "engine/core/Canvas.h"

namespace Debug {

void CCanvasWidget::Render() {
    if (ImGui::Begin(GetName(), &mVisible)) {
        ImGui::DragFloat("Height", &mCanvas.height, 1.0f, 1.0f, 8192.0f);
        ImGui::DragFloat("Aspect Ratio", &mCanvas.aspectRatio, 0.01f, 0.3f,
                         5.0f);
        ImGui::DragFloat("Zoom", &mCanvas.zoom, 0.01f, 0.1f, 10.0f);
        const auto size = mCanvas.GetSize();
        ImGui::TextDisabled("Canvas: %.0f x %.0f", size.x, size.y);
    }
    ImGui::End();
}

} // namespace Debug
