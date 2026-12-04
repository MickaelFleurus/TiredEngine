#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

#include <vulkan/vulkan.h>

namespace Vulkan {

struct SContext;

constexpr uint32_t kFramesInFlight = 2;

// The swapchain plus everything needed to record, submit and present a frame:
// per-frame command buffers, fences and semaphores.
//
//   if (auto frame = swapchain.BeginFrame()) {
//       ... record into frame->cmd ...
//       swapchain.BeginRendering(frame->cmd);   // clears the swapchain image
//       ... draw ...
//       swapchain.EndRendering(frame->cmd);
//       swapchain.EndFrame();
//   }
class CSwapchain {
public:
    struct SFrame {
        VkCommandBuffer cmd;
        uint32_t index; // frame-in-flight slot, in [0, kFramesInFlight)
    };

    explicit CSwapchain(const SContext& context);
    ~CSwapchain();

    CSwapchain(const CSwapchain&) = delete;
    CSwapchain& operator=(const CSwapchain&) = delete;

    // Waits until the frame slot is free, acquires a swapchain image and
    // begins the frame's command buffer. Returns nullopt when nothing can be
    // drawn this frame (minimized window, swapchain being recreated).
    std::optional<SFrame> BeginFrame();
    void BeginRendering(VkCommandBuffer cmd);
    void EndRendering(VkCommandBuffer cmd);
    // Ends the command buffer, submits it and presents.
    void EndFrame();

    VkFormat GetFormat() const {
        return mFormat;
    }
    VkExtent2D GetExtent() const {
        return mExtent;
    }
    uint32_t GetImageCount() const {
        return static_cast<uint32_t>(mImages.size());
    }

private:
    struct SFrameSync {
        VkCommandBuffer cmd = VK_NULL_HANDLE;
        VkFence inFlight = VK_NULL_HANDLE;
        VkSemaphore imageAcquired = VK_NULL_HANDLE;
    };

    void Create();
    void Destroy();
    void Recreate();

    const SContext& mContext;

    VkSwapchainKHR mSwapchain = VK_NULL_HANDLE;
    VkFormat mFormat = VK_FORMAT_UNDEFINED;
    VkExtent2D mExtent{};
    std::vector<VkImage> mImages;
    std::vector<VkImageView> mImageViews;
    // One per swapchain image: a present can still be reading it after the
    // frame slot that signalled it has been reused.
    std::vector<VkSemaphore> mRenderFinished;

    VkCommandPool mCommandPool = VK_NULL_HANDLE;
    std::array<SFrameSync, kFramesInFlight> mFrames{};
    uint32_t mFrameIndex = 0;
    uint32_t mImageIndex = 0;
    bool mNeedsRecreate = false;
};

} // namespace Vulkan
