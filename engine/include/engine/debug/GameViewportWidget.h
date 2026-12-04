#pragma once

#include <vulkan/vulkan.h>

#include "engine/debug/Widget.h"

namespace Vulkan {
class CRenderTarget;
}

namespace Debug {

// Shows the game's render target and resizes it to fit the window.
class CGameViewportWidget : public IWidget {
public:
    explicit CGameViewportWidget(Vulkan::CRenderTarget& target)
        : mTarget(target) {
    }
    ~CGameViewportWidget() override;

    const char* GetName() const override {
        return "Game View";
    }
    void Render() override;

private:
    Vulkan::CRenderTarget& mTarget;
    VkImageView mView = VK_NULL_HANDLE;
    VkDescriptorSet mDescriptor = VK_NULL_HANDLE;
};
} // namespace Debug
