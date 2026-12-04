#pragma once

#include <memory>
#include <unordered_map>
#include <utility>
#include <vector>

#include <imgui.h>
#include <vulkan/vulkan.h>

#include "engine/debug/Widget.h"

union SDL_Event;

namespace Renderer {
class CTextureManager;
}
namespace Vulkan {
struct SContext;
class CSwapchain;
} // namespace Vulkan

namespace Debug {

// Lazily registers engine textures with the ImGui Vulkan backend.
class CTexturePreviews {
public:
    explicit CTexturePreviews(const Renderer::CTextureManager& textures);
    ~CTexturePreviews();

    // Returns an ImGui texture for a bindless texture index (0 if invalid).
    ImTextureID Get(uint32_t textureIndex);
    const Renderer::CTextureManager& GetTextures() const {
        return mTextures;
    }

private:
    const Renderer::CTextureManager& mTextures;
    std::unordered_map<uint32_t, VkDescriptorSet> mDescriptors;
};

// The ImGui editor: menu bar, dockspace and the widgets it owns.
class CEditor {
public:
    CEditor(const Vulkan::SContext& context,
            const Vulkan::CSwapchain& swapchain,
            const Renderer::CTextureManager& textures);
    ~CEditor();

    CEditor(const CEditor&) = delete;
    CEditor& operator=(const CEditor&) = delete;

    template <typename T, typename... Args>
    T& AddWidget(bool visible, Args&&... args) {
        auto widget = std::make_unique<T>(std::forward<Args>(args)...);
        widget->mVisible = visible;
        T& ref = *widget;
        mWidgets.push_back(std::move(widget));
        return ref;
    }

    CTexturePreviews& GetTexturePreviews() {
        return *mPreviews;
    }

    void HandleEvent(const SDL_Event& event);
    // Builds the whole UI for this frame (ImGui::NewFrame ... ImGui::Render).
    void BuildFrame();
    // Records the ImGui draw data. Must be inside the swapchain rendering
    // scope.
    void Render(VkCommandBuffer cmd);

private:
    const Vulkan::SContext& mContext;
    std::unique_ptr<CTexturePreviews> mPreviews;
    std::vector<std::unique_ptr<IWidget>> mWidgets;
};

} // namespace Debug
