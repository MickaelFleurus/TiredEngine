#include "engine/debug/Editor.h"

#include <SDL3/SDL_events.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_vulkan.h>

#include "engine/renderer/TextureManager.h"
#include "engine/vulkan/Context.h"
#include "engine/vulkan/Swapchain.h"

namespace Debug {

CTexturePreviews::CTexturePreviews(const Renderer::CTextureManager& textures)
    : mTextures(textures) {
}

CTexturePreviews::~CTexturePreviews() {
    for (const auto& [index, descriptor] : mDescriptors) {
        ImGui_ImplVulkan_RemoveTexture(descriptor);
    }
}

ImTextureID CTexturePreviews::Get(uint32_t textureIndex) {
    const auto& textures = mTextures.GetTextures();
    if (textureIndex >= textures.size()) {
        return ImTextureID{};
    }
    auto [it, inserted] = mDescriptors.try_emplace(textureIndex);
    if (inserted) {
        // Textures are never unloaded, so the view stays valid.
        it->second = ImGui_ImplVulkan_AddTexture(
            textures[textureIndex].view,
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    }
    return reinterpret_cast<ImTextureID>(it->second);
}

CEditor::CEditor(const Vulkan::SContext& context,
                 const Vulkan::CSwapchain& swapchain,
                 const Renderer::CTextureManager& textures)
    : mContext(context) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard |
                      ImGuiConfigFlags_NavEnableGamepad |
                      ImGuiConfigFlags_DockingEnable;
    ImGui::StyleColorsDark();

    ImGui_ImplSDL3_InitForVulkan(mContext.window);

    const VkFormat colorFormat = swapchain.GetFormat();
    ImGui_ImplVulkan_InitInfo info{};
    info.ApiVersion = VK_API_VERSION_1_3;
    info.Instance = mContext.instance;
    info.PhysicalDevice = mContext.physicalDevice;
    info.Device = mContext.device;
    info.QueueFamily = mContext.graphicsQueueFamilyIndex;
    info.Queue = mContext.graphicsQueue;
    info.DescriptorPoolSize = 1000; // the backend owns its pool
    info.MinImageCount = 2;
    info.ImageCount = swapchain.GetImageCount();
    info.UseDynamicRendering = true;
    info.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
    info.PipelineInfoMain.PipelineRenderingCreateInfo = {
        VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
    info.PipelineInfoMain.PipelineRenderingCreateInfo.colorAttachmentCount = 1;
    info.PipelineInfoMain.PipelineRenderingCreateInfo.pColorAttachmentFormats =
        &colorFormat;
    ImGui_ImplVulkan_Init(&info);

    mPreviews = std::make_unique<CTexturePreviews>(textures);
}

CEditor::~CEditor() {
    vkDeviceWaitIdle(mContext.device);
    mWidgets.clear();  // widgets may own ImGui textures
    mPreviews.reset(); // must go before the backend
    ImGui_ImplVulkan_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
}

void CEditor::HandleEvent(const SDL_Event& event) {
    ImGui_ImplSDL3_ProcessEvent(&event);
}

void CEditor::BuildFrame() {
    ImGui_ImplVulkan_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();

    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("Widgets")) {
            for (auto& widget : mWidgets) {
                ImGui::MenuItem(widget->GetName(), nullptr, &widget->mVisible);
            }
            ImGui::EndMenu();
        }
        const ImGuiIO& io = ImGui::GetIO();
        ImGui::SameLine(ImGui::GetWindowWidth() - 160.0f);
        ImGui::Text("%.0f FPS (%.2f ms)", io.Framerate, 1000.0f / io.Framerate);
        ImGui::EndMainMenuBar();
    }
    ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport(),
                                 ImGuiDockNodeFlags_PassthruCentralNode);
    for (auto& widget : mWidgets) {
        if (widget->mVisible) {
            widget->Render();
        }
    }
    ImGui::Render();
}

void CEditor::Render(VkCommandBuffer cmd) {
    ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), cmd);
}

} // namespace Debug
