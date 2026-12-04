#pragma once

#include <cstdint>
#include <vector>

#include <vulkan/vulkan.h>

#include "engine/utils/Logger.h"
#include "engine/vulkan/GpuBuffer.h"
#include "engine/vulkan/StagingBuffer.h"

namespace Vulkan {

struct SContext;

class CDeviceBuffer {
public:
    CDeviceBuffer(const SContext& context, VkDeviceSize size,
                  VkBufferUsageFlags usage, CStagingBuffer& stagingBuffer);

    template <typename T>
    bool AppendData(const T& data) {
        return AppendData(std::vector<T>{data});
    }

    template <typename T>
    bool AppendData(const std::vector<T>& data) {
        const auto alignment = mContext.physicalDeviceProperties.limits
                                   .minStorageBufferOffsetAlignment;
        // Elements are tightly packed: shaders read them as a plain array.
        // Only the block size is rounded up, so the next block starts
        // aligned.
        const auto alignedItemSize = sizeof(T);
        const auto totalSize =
            (sizeof(T) * data.size() + alignment - 1) / alignment * alignment;

        const auto optRange = mBuffer.GetMemoryBlocks().Allocate(totalSize);
        if (!optRange.has_value()) {
            LOG_FATAL("Not enough space to append data in data buffer!");
            return false;
        }
        return WriteData(reinterpret_cast<const uint8_t*>(data.data()),
                         sizeof(T), alignedItemSize, data.size(),
                         optRange->offset);
    }

    template <typename T>
    bool UpdateData(const T& data, const Utils::SBufferRange& range) {
        return UpdateData(std::vector<T>{data}, range);
    }

    // Overwrites an already-allocated range (e.g. one previously returned
    // via AppendData) with new data. Same host-visible-vs-device-local
    // rules as AppendData. Caller is responsible for `range` fitting `data`.
    template <typename T>
    bool UpdateData(const std::vector<T>& data,
                    const Utils::SBufferRange& range) {
        const auto alignment = mContext.physicalDeviceProperties.limits
                                   .minStorageBufferOffsetAlignment;
        // Elements are tightly packed: shaders read them as a plain array.
        // Only the block size is rounded up, so the next block starts
        // aligned.
        const auto alignedItemSize = sizeof(T);
        const auto totalSize =
            (sizeof(T) * data.size() + alignment - 1) / alignment * alignment;
        if (totalSize > range.size) {
            LOG_FATAL("UpdateData: data does not fit in supplied range!");
            return false;
        }
        return WriteData(reinterpret_cast<const uint8_t*>(data.data()),
                         sizeof(T), alignedItemSize, data.size(), range.offset);
    }

    void Flush();

private:
    struct SPendingWrite {
        std::vector<uint8_t> data;
        VkDeviceSize dstOffset;
    };

    bool WriteData(const uint8_t* items, size_t itemSize,
                   size_t alignedItemSize, size_t itemCount,
                   VkDeviceSize dstOffset);
    const SContext& mContext;

    CGPUBuffer mBuffer;
    CStagingBuffer& mStagingBuffer;
    std::vector<SPendingWrite> mPendingWrites;
};
} // namespace Vulkan
