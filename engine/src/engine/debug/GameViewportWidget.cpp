#include "engine/debug/GameViewportWidget.h"

#include <algorithm>

#include <imgui.h>
#include <imgui_impl_vulkan.h>

#include "engine/vulkan/RenderTarget.h"

namespace Debug {

CGameViewportWidget::~CGameViewportWidget() {
    if (mDescriptor != VK_NULL_HANDLE) {
        ImGui_ImplVulkan_RemoveTexture(mDescriptor);
    }
}

void CGameViewportWidget::Render() {
    if (!ImGui::Begin(GetName(), &mVisible)) {
        ImGui::End();
        return;
    }

    // The view changes when the target is resized.
    if (mTarget.GetImageView() != mView) {
        if (mDescriptor != VK_NULL_HANDLE) {
            ImGui_ImplVulkan_RemoveTexture(mDescriptor);
        }
        mView = mTarget.GetImageView();
        mDescriptor = ImGui_ImplVulkan_AddTexture(
            mView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    }

    const ImVec2 available = ImGui::GetContentRegionAvail();
    const VkExtent2D extent = mTarget.GetExtent();
    if (available.x > 0.0f && available.y > 0.0f) {
        // Letterbox the current image into the available space...
        const float scale =
            std::min(available.x / extent.width, available.y / extent.height);
        const ImVec2 size{extent.width * scale, extent.height * scale};
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() +
                             (available.x - size.x) * 0.5f);
        ImGui::Image(reinterpret_cast<ImTextureID>(mDescriptor), size);

        // ...and render at the window's pixel size from the next frame on.
        const ImVec2 pixelScale = ImGui::GetIO().DisplayFramebufferScale;
        mTarget.RequestResize(
            {static_cast<uint32_t>(available.x * std::max(pixelScale.x, 1.0f)),
             static_cast<uint32_t>(available.y *
                                   std::max(pixelScale.y, 1.0f))});
    }
    ImGui::End();
}

} // namespace Debug
