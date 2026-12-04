#pragma once

#include <cstdint>
#include <functional>
#include <string>

#include <vk_mem_alloc.h>
#include <vulkan/vulkan.h>

struct SDL_Window;

namespace Vulkan {

constexpr uint32_t kMaxBindlessTextures = 256;

// Everything that lives as long as the Vulkan device: instance, device, the
// single graphics queue (also used for present and uploads), VMA and the
// bindless texture descriptor set. Not copyable, not movable.
struct SContext {
    SContext(SDL_Window* window, const std::string& appName);
    ~SContext();

    SContext(const SContext&) = delete;
    SContext& operator=(const SContext&) = delete;

    // Records commands with `record`, submits them on the graphics queue and
    // waits for completion. Meant for uploads and other one-off work.
    void
    ImmediateSubmit(const std::function<void(VkCommandBuffer)>& record) const;

    SDL_Window* window = nullptr;

    VkInstance instance = VK_NULL_HANDLE;
    VkDebugUtilsMessengerEXT debugMessenger = VK_NULL_HANDLE;
    VkSurfaceKHR surface = VK_NULL_HANDLE;

    VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
    VkPhysicalDeviceProperties physicalDeviceProperties{};

    VkDevice device = VK_NULL_HANDLE;
    VkQueue graphicsQueue = VK_NULL_HANDLE;
    uint32_t graphicsQueueFamilyIndex = 0;

    VmaAllocator vmaAllocator = VK_NULL_HANDLE;

    VkDescriptorPool bindlessPool = VK_NULL_HANDLE;
    VkDescriptorSetLayout bindlessTextureSetLayout = VK_NULL_HANDLE;
    VkDescriptorSet bindlessTextureSet = VK_NULL_HANDLE;

private:
    VkCommandPool mImmediatePool = VK_NULL_HANDLE;
    VkCommandBuffer mImmediateCmd = VK_NULL_HANDLE;
    VkFence mImmediateFence = VK_NULL_HANDLE;
};

// Records a full-subresource image layout transition (synchronization2).
void TransitionImage(VkCommandBuffer cmd, VkImage image, VkImageLayout from,
                     VkImageLayout to,
                     VkImageAspectFlags aspect = VK_IMAGE_ASPECT_COLOR_BIT);

} // namespace Vulkan
