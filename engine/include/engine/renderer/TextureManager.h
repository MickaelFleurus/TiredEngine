#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include <vk_mem_alloc.h>
#include <vulkan/vulkan.h>

struct SDL_Surface;

namespace Vulkan {
struct SContext;
}

namespace Renderer {

struct STexture {
    std::string name;
    VkImage image = VK_NULL_HANDLE;
    VmaAllocation allocation = VK_NULL_HANDLE;
    VkImageView view = VK_NULL_HANDLE;
    uint32_t width = 0;
    uint32_t height = 0;
};

// Owns every GPU texture. A texture's index in GetTextures() is also its slot
// in the bindless texture array used by the shaders.
class CTextureManager {
public:
    explicit CTextureManager(const Vulkan::SContext& context);
    ~CTextureManager();

    CTextureManager(const CTextureManager&) = delete;
    CTextureManager& operator=(const CTextureManager&) = delete;

    // Both return the bindless index of the texture. Loading a name that is
    // already loaded returns the existing texture.
    std::optional<uint32_t> Load(const std::filesystem::path& file);
    std::optional<uint32_t> Load(const std::string& name, SDL_Surface* surface);

    std::optional<uint32_t> Find(const std::string& name) const;
    const std::vector<STexture>& GetTextures() const {
        return mTextures;
    }

private:
    const Vulkan::SContext& mContext;
    VkSampler mSampler = VK_NULL_HANDLE;
    std::vector<STexture> mTextures;
    std::unordered_map<std::string, uint32_t> mIndexByName;
};

} // namespace Renderer
