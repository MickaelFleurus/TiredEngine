#include "engine/vulkan/Buffer.h"

#include <utility>

#include "engine/utils/Logger.h"
#include "engine/vulkan/Context.h"

namespace Vulkan {

CBuffer::CBuffer(const SContext& context, VkDeviceSize size,
                 VkBufferUsageFlags usage, EMemory memory)
    : mAllocator(context.vmaAllocator), mSize(size) {
    VkBufferCreateInfo bufferInfo{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bufferInfo.size = size;
    bufferInfo.usage = usage;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    VmaAllocationCreateInfo allocInfo{};
    allocInfo.usage = VMA_MEMORY_USAGE_AUTO;
    if (memory == EMemory::CpuToGpu) {
        allocInfo.flags =
            VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
            VMA_ALLOCATION_CREATE_MAPPED_BIT;
    }

    VmaAllocationInfo result{};
    if (vmaCreateBuffer(mAllocator, &bufferInfo, &allocInfo, &mBuffer,
                        &mAllocation, &result) != VK_SUCCESS) {
        LOG_FATAL("Failed to create a buffer of {} bytes", size);
        return;
    }
    mMapped = result.pMappedData;

    if (usage & VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT) {
        VkBufferDeviceAddressInfo addressInfo{
            VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO};
        addressInfo.buffer = mBuffer;
        mDeviceAddress = vkGetBufferDeviceAddress(context.device, &addressInfo);
    }
}

CBuffer::~CBuffer() {
    Destroy();
}

CBuffer::CBuffer(CBuffer&& other) noexcept {
    *this = std::move(other);
}

CBuffer& CBuffer::operator=(CBuffer&& other) noexcept {
    if (this != &other) {
        Destroy();
        mAllocator = std::exchange(other.mAllocator, VK_NULL_HANDLE);
        mBuffer = std::exchange(other.mBuffer, VK_NULL_HANDLE);
        mAllocation = std::exchange(other.mAllocation, VK_NULL_HANDLE);
        mSize = std::exchange(other.mSize, 0);
        mDeviceAddress = std::exchange(other.mDeviceAddress, 0);
        mMapped = std::exchange(other.mMapped, nullptr);
    }
    return *this;
}

void CBuffer::Destroy() {
    if (mBuffer != VK_NULL_HANDLE) {
        vmaDestroyBuffer(mAllocator, mBuffer, mAllocation);
        mBuffer = VK_NULL_HANDLE;
    }
}

} // namespace Vulkan
