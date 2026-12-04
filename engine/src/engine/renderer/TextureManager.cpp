#include "engine/renderer/TextureManager.h"

#include <cstring>
#include <memory>

#include <SDL3/SDL_surface.h>
#include <SDL3_image/SDL_image.h>

#include "engine/utils/Logger.h"
#include "engine/vulkan/Buffer.h"
#include "engine/vulkan/Context.h"

namespace {

using SurfacePtr = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;

VkSampler CreateSampler(VkDevice device) {
    VkSamplerCreateInfo info{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    info.magFilter = VK_FILTER_LINEAR;
    info.minFilter = VK_FILTER_LINEAR;
    info.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    info.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    info.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    info.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    VkSampler sampler = VK_NULL_HANDLE;
    vkCreateSampler(device, &info, nullptr, &sampler);
    return sampler;
}

} // namespace

namespace Renderer {

CTextureManager::CTextureManager(const Vulkan::SContext& context)
    : mContext(context), mSampler(CreateSampler(context.device)) {
}

CTextureManager::~CTextureManager() {
    vkDeviceWaitIdle(mContext.device);
    for (auto& texture : mTextures) {
        vkDestroyImageView(mContext.device, texture.view, nullptr);
        vmaDestroyImage(mContext.vmaAllocator, texture.image,
                        texture.allocation);
    }
    vkDestroySampler(mContext.device, mSampler, nullptr);
}

std::optional<uint32_t>
CTextureManager::Load(const std::filesystem::path& file) {
    const std::string name = file.stem().string();
    if (auto existing = Find(name)) {
        return existing;
    }
    SurfacePtr surface{IMG_Load(file.string().c_str()), &SDL_DestroySurface};
    if (!surface) {
        LOG_ERROR("Failed to load texture {}: {}", file.string(),
                  SDL_GetError());
        return std::nullopt;
    }
    return Load(name, surface.get());
}

std::optional<uint32_t> CTextureManager::Load(const std::string& name,
                                              SDL_Surface* surface) {
    if (auto existing = Find(name)) {
        return existing;
    }
    if (mTextures.size() >= Vulkan::kMaxBindlessTextures) {
        LOG_ERROR("Cannot load {}: all {} bindless texture slots are used",
                  name, Vulkan::kMaxBindlessTextures);
        return std::nullopt;
    }

    SurfacePtr rgba{SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGBA32),
                    &SDL_DestroySurface};
    if (!rgba || !SDL_LockSurface(rgba.get())) {
        LOG_ERROR("Failed to convert texture {} to RGBA32", name);
        return std::nullopt;
    }

    STexture texture{.name = name,
                     .width = static_cast<uint32_t>(rgba->w),
                     .height = static_cast<uint32_t>(rgba->h)};

    // Tightly pack the rows into a staging buffer.
    const std::size_t rowSize = std::size_t{texture.width} * 4;
    Vulkan::CBuffer staging(mContext, rowSize * texture.height,
                            VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                            Vulkan::EMemory::CpuToGpu);
    auto* dst = static_cast<uint8_t*>(staging.GetMapped());
    const auto* src = static_cast<const uint8_t*>(rgba->pixels);
    for (uint32_t row = 0; row < texture.height; ++row) {
        std::memcpy(dst + row * rowSize, src + row * rgba->pitch, rowSize);
    }
    SDL_UnlockSurface(rgba.get());

    VkImageCreateInfo imageInfo{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.format = VK_FORMAT_R8G8B8A8_UNORM;
    imageInfo.extent = {texture.width, texture.height, 1};
    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = 1;
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    imageInfo.usage =
        VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    VmaAllocationCreateInfo allocInfo{};
    allocInfo.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
    if (vmaCreateImage(mContext.vmaAllocator, &imageInfo, &allocInfo,
                       &texture.image, &texture.allocation,
                       nullptr) != VK_SUCCESS) {
        LOG_ERROR("Failed to create a {}x{} image for {}", texture.width,
                  texture.height, name);
        return std::nullopt;
    }

    mContext.ImmediateSubmit([&](VkCommandBuffer cmd) {
        Vulkan::TransitionImage(cmd, texture.image, VK_IMAGE_LAYOUT_UNDEFINED,
                                VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        VkBufferImageCopy region{};
        region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        region.imageExtent = imageInfo.extent;
        vkCmdCopyBufferToImage(cmd, staging.Get(), texture.image,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1,
                               &region);
        Vulkan::TransitionImage(cmd, texture.image,
                                VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    });

    VkImageViewCreateInfo viewInfo{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    viewInfo.image = texture.image;
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = imageInfo.format;
    viewInfo.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    vkCreateImageView(mContext.device, &viewInfo, nullptr, &texture.view);

    const auto index = static_cast<uint32_t>(mTextures.size());
    const VkDescriptorImageInfo descriptor{
        mSampler, texture.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    write.dstSet = mContext.bindlessTextureSet;
    write.dstBinding = 0;
    write.dstArrayElement = index;
    write.descriptorCount = 1;
    write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    write.pImageInfo = &descriptor;
    vkUpdateDescriptorSets(mContext.device, 1, &write, 0, nullptr);

    mTextures.push_back(std::move(texture));
    mIndexByName.emplace(name, index);
    return index;
}

std::optional<uint32_t> CTextureManager::Find(const std::string& name) const {
    if (auto it = mIndexByName.find(name); it != mIndexByName.end()) {
        return it->second;
    }
    return std::nullopt;
}

} // namespace Renderer
