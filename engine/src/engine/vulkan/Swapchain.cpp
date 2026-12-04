#include "engine/vulkan/Swapchain.h"

#include <algorithm>

#include <SDL3/SDL_video.h>

#include "engine/utils/Logger.h"
#include "engine/vulkan/Context.h"

namespace {

VkSurfaceFormatKHR ChooseSurfaceFormat(VkPhysicalDevice device,
                                       VkSurfaceKHR surface) {
    uint32_t count = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &count, nullptr);
    std::vector<VkSurfaceFormatKHR> formats(count);
    vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &count,
                                         formats.data());
    for (const auto& format : formats) {
        if (format.format == VK_FORMAT_B8G8R8A8_SRGB &&
            format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            return format;
        }
    }
    return formats.front();
}

VkPresentModeKHR ChoosePresentMode(VkPhysicalDevice device,
                                   VkSurfaceKHR surface) {
    uint32_t count = 0;
    vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &count, nullptr);
    std::vector<VkPresentModeKHR> modes(count);
    vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &count,
                                              modes.data());
    const bool hasMailbox =
        std::ranges::find(modes, VK_PRESENT_MODE_MAILBOX_KHR) != modes.end();
    return hasMailbox ? VK_PRESENT_MODE_MAILBOX_KHR : VK_PRESENT_MODE_FIFO_KHR;
}

} // namespace

namespace Vulkan {

CSwapchain::CSwapchain(const SContext& context) : mContext(context) {
    VkCommandPoolCreateInfo poolInfo{
        VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    poolInfo.queueFamilyIndex = mContext.graphicsQueueFamilyIndex;
    vkCreateCommandPool(mContext.device, &poolInfo, nullptr, &mCommandPool);

    VkCommandBufferAllocateInfo cmdInfo{
        VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    cmdInfo.commandPool = mCommandPool;
    cmdInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cmdInfo.commandBufferCount = 1;

    VkFenceCreateInfo fenceInfo{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    VkSemaphoreCreateInfo semaphoreInfo{
        VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};

    for (auto& frame : mFrames) {
        vkAllocateCommandBuffers(mContext.device, &cmdInfo, &frame.cmd);
        vkCreateFence(mContext.device, &fenceInfo, nullptr, &frame.inFlight);
        vkCreateSemaphore(mContext.device, &semaphoreInfo, nullptr,
                          &frame.imageAcquired);
    }
    Create();
}

CSwapchain::~CSwapchain() {
    vkDeviceWaitIdle(mContext.device);
    Destroy();
    for (auto& frame : mFrames) {
        vkDestroyFence(mContext.device, frame.inFlight, nullptr);
        vkDestroySemaphore(mContext.device, frame.imageAcquired, nullptr);
    }
    vkDestroyCommandPool(mContext.device, mCommandPool, nullptr);
}

void CSwapchain::Create() {
    VkSurfaceCapabilitiesKHR caps;
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(mContext.physicalDevice,
                                              mContext.surface, &caps);
    mExtent = caps.currentExtent;
    if (mExtent.width == UINT32_MAX) {
        int width = 0;
        int height = 0;
        SDL_GetWindowSizeInPixels(mContext.window, &width, &height);
        mExtent.width =
            std::clamp(static_cast<uint32_t>(width), caps.minImageExtent.width,
                       caps.maxImageExtent.width);
        mExtent.height =
            std::clamp(static_cast<uint32_t>(height),
                       caps.minImageExtent.height, caps.maxImageExtent.height);
    }
    if (mExtent.width == 0 || mExtent.height == 0) {
        return; // minimized: try again next frame
    }

    uint32_t imageCount = caps.minImageCount + 1;
    if (caps.maxImageCount > 0) {
        imageCount = std::min(imageCount, caps.maxImageCount);
    }

    const VkSurfaceFormatKHR surfaceFormat =
        ChooseSurfaceFormat(mContext.physicalDevice, mContext.surface);
    mFormat = surfaceFormat.format;

    VkSwapchainCreateInfoKHR info{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
    info.surface = mContext.surface;
    info.minImageCount = imageCount;
    info.imageFormat = surfaceFormat.format;
    info.imageColorSpace = surfaceFormat.colorSpace;
    info.imageExtent = mExtent;
    info.imageArrayLayers = 1;
    info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    info.preTransform = caps.currentTransform;
    info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    info.presentMode =
        ChoosePresentMode(mContext.physicalDevice, mContext.surface);
    info.clipped = VK_TRUE;
    if (vkCreateSwapchainKHR(mContext.device, &info, nullptr, &mSwapchain) !=
        VK_SUCCESS) {
        LOG_FATAL("Failed to create the swapchain");
        return;
    }

    vkGetSwapchainImagesKHR(mContext.device, mSwapchain, &imageCount, nullptr);
    mImages.resize(imageCount);
    vkGetSwapchainImagesKHR(mContext.device, mSwapchain, &imageCount,
                            mImages.data());

    VkSemaphoreCreateInfo semaphoreInfo{
        VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    for (VkImage image : mImages) {
        VkImageViewCreateInfo viewInfo{
            VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        viewInfo.image = image;
        viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        viewInfo.format = mFormat;
        viewInfo.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        vkCreateImageView(mContext.device, &viewInfo, nullptr,
                          &mImageViews.emplace_back());
        vkCreateSemaphore(mContext.device, &semaphoreInfo, nullptr,
                          &mRenderFinished.emplace_back());
    }
}

void CSwapchain::Destroy() {
    for (VkImageView view : mImageViews) {
        vkDestroyImageView(mContext.device, view, nullptr);
    }
    for (VkSemaphore semaphore : mRenderFinished) {
        vkDestroySemaphore(mContext.device, semaphore, nullptr);
    }
    mImageViews.clear();
    mRenderFinished.clear();
    mImages.clear();
    if (mSwapchain != VK_NULL_HANDLE) {
        vkDestroySwapchainKHR(mContext.device, mSwapchain, nullptr);
        mSwapchain = VK_NULL_HANDLE;
    }
}

void CSwapchain::Recreate() {
    vkDeviceWaitIdle(mContext.device);
    Destroy();
    Create();
    mNeedsRecreate = false;
}

std::optional<CSwapchain::SFrame> CSwapchain::BeginFrame() {
    if (mNeedsRecreate || mSwapchain == VK_NULL_HANDLE) {
        Recreate();
        if (mSwapchain == VK_NULL_HANDLE) {
            return std::nullopt;
        }
    }

    SFrameSync& frame = mFrames[mFrameIndex];
    vkWaitForFences(mContext.device, 1, &frame.inFlight, VK_TRUE, UINT64_MAX);

    const VkResult acquired = vkAcquireNextImageKHR(
        mContext.device, mSwapchain, UINT64_MAX, frame.imageAcquired,
        VK_NULL_HANDLE, &mImageIndex);
    if (acquired == VK_ERROR_OUT_OF_DATE_KHR) {
        mNeedsRecreate = true;
        return std::nullopt;
    }
    if (acquired == VK_SUBOPTIMAL_KHR) {
        mNeedsRecreate = true; // still usable this frame
    } else if (acquired != VK_SUCCESS) {
        LOG_ERROR("vkAcquireNextImageKHR failed: {}",
                  static_cast<int>(acquired));
        return std::nullopt;
    }

    vkResetFences(mContext.device, 1, &frame.inFlight);
    vkResetCommandBuffer(frame.cmd, 0);
    VkCommandBufferBeginInfo beginInfo{
        VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(frame.cmd, &beginInfo);
    return SFrame{frame.cmd, mFrameIndex};
}

void CSwapchain::BeginRendering(VkCommandBuffer cmd) {
    TransitionImage(cmd, mImages[mImageIndex], VK_IMAGE_LAYOUT_UNDEFINED,
                    VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

    VkRenderingAttachmentInfo color{
        VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    color.imageView = mImageViews[mImageIndex];
    color.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    color.clearValue.color = {{0.0f, 0.0f, 0.0f, 1.0f}};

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

void CSwapchain::EndRendering(VkCommandBuffer cmd) {
    vkCmdEndRendering(cmd);
    TransitionImage(cmd, mImages[mImageIndex],
                    VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                    VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
}

void CSwapchain::EndFrame() {
    SFrameSync& frame = mFrames[mFrameIndex];
    vkEndCommandBuffer(frame.cmd);

    VkSemaphoreSubmitInfo wait{VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO};
    wait.semaphore = frame.imageAcquired;
    wait.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSemaphoreSubmitInfo signal{VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO};
    signal.semaphore = mRenderFinished[mImageIndex];
    signal.stageMask = VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT;
    VkCommandBufferSubmitInfo cmdInfo{
        VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO};
    cmdInfo.commandBuffer = frame.cmd;

    VkSubmitInfo2 submit{VK_STRUCTURE_TYPE_SUBMIT_INFO_2};
    submit.waitSemaphoreInfoCount = 1;
    submit.pWaitSemaphoreInfos = &wait;
    submit.commandBufferInfoCount = 1;
    submit.pCommandBufferInfos = &cmdInfo;
    submit.signalSemaphoreInfoCount = 1;
    submit.pSignalSemaphoreInfos = &signal;
    vkQueueSubmit2(mContext.graphicsQueue, 1, &submit, frame.inFlight);

    VkPresentInfoKHR present{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
    present.waitSemaphoreCount = 1;
    present.pWaitSemaphores = &mRenderFinished[mImageIndex];
    present.swapchainCount = 1;
    present.pSwapchains = &mSwapchain;
    present.pImageIndices = &mImageIndex;
    const VkResult presented =
        vkQueuePresentKHR(mContext.graphicsQueue, &present);
    if (presented == VK_ERROR_OUT_OF_DATE_KHR ||
        presented == VK_SUBOPTIMAL_KHR) {
        mNeedsRecreate = true;
    } else if (presented != VK_SUCCESS) {
        LOG_ERROR("vkQueuePresentKHR failed: {}", static_cast<int>(presented));
    }

    mFrameIndex = (mFrameIndex + 1) % kFramesInFlight;
}

} // namespace Vulkan
