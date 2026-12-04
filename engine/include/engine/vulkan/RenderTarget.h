#pragma once

#include <optional>

#include <vk_mem_alloc.h>
#include <vulkan/vulkan.h>

namespace Vulkan {

struct SContext;

// An offscreen color image the game is rendered into, then sampled by the
// editor's "Game View" window.
class CRenderTarget {
public:
    CRenderTarget(const SContext& context, VkFormat format, VkExtent2D extent);
    ~CRenderTarget();

    CRenderTarget(const CRenderTarget&) = delete;
    CRenderTarget& operator=(const CRenderTarget&) = delete;

    // Resizes are deferred to ApplyPendingResize(), which must be called while
    // no frame is being recorded (it waits for the GPU to be idle).
    void RequestResize(VkExtent2D extent);
    void ApplyPendingResize();

    // Starts rendering into the target (cleared) and sets viewport/scissor.
    void BeginRendering(VkCommandBuffer cmd);
    // Ends rendering and makes the image ready to be sampled.
    void EndRendering(VkCommandBuffer cmd);

    VkFormat GetFormat() const {
        return mFormat;
    }
    VkExtent2D GetExtent() const {
        return mExtent;
    }
    VkImageView GetImageView() const {
        return mView;
    }

private:
    void Create(VkExtent2D extent);
    void Destroy();

    const SContext& mContext;
    const VkFormat mFormat;
    VkExtent2D mExtent{};
    std::optional<VkExtent2D> mPendingExtent;

    VkImage mImage = VK_NULL_HANDLE;
    VmaAllocation mAllocation = VK_NULL_HANDLE;
    VkImageView mView = VK_NULL_HANDLE;
};

} // namespace Vulkan
