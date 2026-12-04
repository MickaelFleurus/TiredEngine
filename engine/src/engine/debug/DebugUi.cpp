#include "engine/debug/DebugUi.h"

#include <SDL3/SDL_events.h>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_vulkan.h>

#include "engine/vulkan/VulkanContext.h"
#include "engine/vulkan/VulkanSwapchain.h"

namespace Debug {

CDebugUi::CDebugUi(const Vulkan::SContext& context,
                   const Vulkan::CSwapchain& swapchain)
    : mDevice(context.device) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();

    ImGui_ImplSDL3_InitForVulkan(context.window.get());

    const VkFormat colorFormat = swapchain.GetImageFormat();
    VkPipelineRenderingCreateInfo renderingInfo{
        VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
    renderingInfo.colorAttachmentCount = 1;
    renderingInfo.pColorAttachmentFormats = &colorFormat;
    renderingInfo.depthAttachmentFormat = swapchain.GetDepthFormat();

    ImGui_ImplVulkan_InitInfo info{};
    info.ApiVersion = VK_API_VERSION_1_3;
    info.Instance = context.instance;
    info.PhysicalDevice = context.physicalDevice;
    info.Device = context.device;
    info.QueueFamily = context.graphicsQueueFamilyIndex;
    info.Queue = context.graphicsQueue;
    info.DescriptorPoolSize = 64;
    info.MinImageCount = 2;
    info.ImageCount = static_cast<uint32_t>(swapchain.GetImagesCount());
    info.UseDynamicRendering = true;
    info.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
    info.PipelineInfoMain.PipelineRenderingCreateInfo = renderingInfo;
    ImGui_ImplVulkan_Init(&info);
}

CDebugUi::~CDebugUi() {
    vkDeviceWaitIdle(mDevice);
    ImGui_ImplVulkan_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
}

void CDebugUi::HandleEvent(const SDL_Event& event) {
    ImGui_ImplSDL3_ProcessEvent(&event);
    if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_F1 &&
        !event.key.repeat) {
        mVisible = !mVisible;
    }
}

bool CDebugUi::WantsKeyboard() const {
    return ImGui::GetIO().WantCaptureKeyboard;
}

void CDebugUi::BuildFrame() {
    ImGui_ImplVulkan_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
    if (mVisible) {
        DrawMenuBar();
        for (auto& panel : mPanels) {
            if (panel->mVisible) {
                panel->Draw();
            }
        }
    }
    ImGui::Render();
}

void CDebugUi::Render(VkCommandBuffer cmd) {
    ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), cmd);
}

void CDebugUi::DrawMenuBar() {
    if (!ImGui::BeginMainMenuBar()) {
        return;
    }
    if (ImGui::BeginMenu("Panels")) {
        for (auto& panel : mPanels) {
            ImGui::MenuItem(panel->GetName(), nullptr, &panel->mVisible);
        }
        ImGui::EndMenu();
    }
    ImGui::TextDisabled("F1 to hide");
    ImGui::EndMainMenuBar();
}

} // namespace Debug
