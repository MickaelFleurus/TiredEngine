#pragma once

#include <algorithm>
#include <cstring>
#include <span>

#include <vk_mem_alloc.h>
#include <vulkan/vulkan.h>

namespace Vulkan {

struct SContext;

enum class EMemory {
    GpuOnly,  // device local, filled through uploads
    CpuToGpu, // persistently mapped, written from the CPU every frame
};

// Owning wrapper around a VkBuffer + its VMA allocation.
// Buffers created with VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT expose their
// device address; CpuToGpu buffers expose a mapped pointer.
class CBuffer {
public:
    CBuffer() = default;
    CBuffer(const SContext& context, VkDeviceSize size,
            VkBufferUsageFlags usage, EMemory memory);
    ~CBuffer();

    CBuffer(CBuffer&& other) noexcept;
    CBuffer& operator=(CBuffer&& other) noexcept;
    CBuffer(const CBuffer&) = delete;
    CBuffer& operator=(const CBuffer&) = delete;

    // Copies `data` to the start of a mapped (CpuToGpu) buffer. Returns the
    // number of elements written, clamped to the buffer capacity.
    template <typename T>
    std::size_t Write(std::span<const T> data) {
        const std::size_t count =
            std::min<std::size_t>(data.size(), mSize / sizeof(T));
        if (mMapped && count > 0) {
            std::memcpy(mMapped, data.data(), count * sizeof(T));
        }
        return count;
    }

    VkBuffer Get() const {
        return mBuffer;
    }
    VkDeviceSize GetSize() const {
        return mSize;
    }
    VkDeviceAddress GetDeviceAddress() const {
        return mDeviceAddress;
    }
    void* GetMapped() const {
        return mMapped;
    }

private:
    void Destroy();

    VmaAllocator mAllocator = VK_NULL_HANDLE;
    VkBuffer mBuffer = VK_NULL_HANDLE;
    VmaAllocation mAllocation = VK_NULL_HANDLE;
    VkDeviceSize mSize = 0;
    VkDeviceAddress mDeviceAddress = 0;
    void* mMapped = nullptr;
};

} // namespace Vulkan
