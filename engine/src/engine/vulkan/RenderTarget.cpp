#include "engine/vulkan/RenderTarget.h"

#include <algorithm>

#include "engine/utils/Logger.h"
#include "engine/vulkan/Context.h"

namespace Vulkan {

CRenderTarget::CRenderTarget(const SContext& context, VkFormat format,
                             VkExtent2D extent)
    : mContext(context), mFormat(format) {
    Create(extent);
}

CRenderTarget::~CRenderTarget() {
    vkDeviceWaitIdle(mContext.device);
    Destroy();
}

void CRenderTarget::RequestResize(VkExtent2D extent) {
    const uint32_t maxSize =
        mContext.physicalDeviceProperties.limits.maxImageDimension2D;
    extent.width = std::clamp(extent.width, 1u, maxSize);
    extent.height = std::clamp(extent.height, 1u, maxSize);
    if (extent.width != mExtent.width || extent.height != mExtent.height) {
        mPendingExtent = extent;
    }
}

void CRenderTarget::ApplyPendingResize() {
    if (!mPendingExtent) {
        return;
    }
    vkDeviceWaitIdle(mContext.device);
    Destroy();
    Create(*mPendingExtent);
    mPendingExtent.reset();
}

void CRenderTarget::BeginRendering(VkCommandBuffer cmd) {
    TransitionImage(cmd, mImage, VK_IMAGE_LAYOUT_UNDEFINED,
                    VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

    VkRenderingAttachmentInfo color{
        VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    color.imageView = mView;
    color.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    color.clearValue.color = {{0.035f, 0.04f, 0.045f, 1.0f}};

    VkRenderingInfo info{VK_STRUCTURE_TYPE_RENDERING_INFO};
    info.renderArea = {{0, 0}, mExtent};
    info.layerCount = 1;
    info.colorAttachmentCount = 1;
    info.pColorAttachments = &color;
    vkCmdBeginRendering(cmd, &info);

    const VkViewport viewport{0.0f,
                              0.0f,
                              static_cast<float>(mExtent.width),
                              static_cast<float>(mExtent.height),
                              0.0f,
                              1.0f};
    const VkRect2D scissor{{0, 0}, mExtent};
    vkCmdSetViewport(cmd, 0, 1, &viewport);
    vkCmdSetScissor(cmd, 0, 1, &scissor);
}

void CRenderTarget::EndRendering(VkCommandBuffer cmd) {
    vkCmdEndRendering(cmd);
    TransitionImage(cmd, mImage, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                    VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
}

void CRenderTarget::Create(VkExtent2D extent) {
    mExtent = extent;

    VkImageCreateInfo imageInfo{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.format = mFormat;
    imageInfo.extent = {extent.width, extent.height, 1};
    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = 1;
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    imageInfo.usage =
        VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;

    VmaAllocationCreateInfo allocInfo{};
    allocInfo.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
    if (vmaCreateImage(mContext.vmaAllocator, &imageInfo, &allocInfo, &mImage,
                       &mAllocation, nullptr) != VK_SUCCESS) {
        LOG_FATAL("Failed to create a {}x{} render target", extent.width,
                  extent.height);
        return;
    }

    VkImageViewCreateInfo viewInfo{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    viewInfo.image = mImage;
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = mFormat;
    viewInfo.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    vkCreateImageView(mContext.device, &viewInfo, nullptr, &mView);
}

void CRenderTarget::Destroy() {
    if (mView != VK_NULL_HANDLE) {
        vkDestroyImageView(mContext.device, mView, nullptr);
        mView = VK_NULL_HANDLE;
    }
    if (mImage != VK_NULL_HANDLE) {
        vmaDestroyImage(mContext.vmaAllocator, mImage, mAllocation);
        mImage = VK_NULL_HANDLE;
    }
}

} // namespace Vulkan
