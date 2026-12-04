#pragma once

#include <memory>
#include <utility>
#include <vector>

#include <vulkan/vulkan.h>

#include "engine/debug/IPanel.h"

union SDL_Event;

namespace Vulkan {
struct SContext;
class CSwapchain;
} // namespace Vulkan

namespace Debug {
class CDebugUi {
public:
    CDebugUi(const Vulkan::SContext& context,
             const Vulkan::CSwapchain& swapchain);
    ~CDebugUi();

    CDebugUi(const CDebugUi&) = delete;
    CDebugUi& operator=(const CDebugUi&) = delete;

    template <typename T, typename... Args>
    T& AddPanel(Args&&... args) {
        auto panel = std::make_unique<T>(std::forward<Args>(args)...);
        T& ref = *panel;
        mPanels.push_back(std::move(panel));
        return ref;
    }

    void HandleEvent(const SDL_Event& event);
    bool WantsKeyboard() const;
    void BuildFrame();
    void Render(VkCommandBuffer cmd);

private:
    void DrawMenuBar();

    VkDevice mDevice;
    std::vector<std::unique_ptr<IPanel>> mPanels;
    bool mVisible = true;
};
} // namespace Debug
