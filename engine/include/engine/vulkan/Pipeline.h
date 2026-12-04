#pragma once

#include <cstdint>
#include <filesystem>

#include <vulkan/vulkan.h>

namespace Vulkan {

struct SContext;

struct SGraphicsPipelineDesc {
    // Path without extension: "<shaderBase>.vert.spv" and
    // "<shaderBase>.frag.spv" are loaded.
    std::filesystem::path shaderBase;
    VkFormat colorFormat = VK_FORMAT_UNDEFINED;
    uint32_t pushConstantSize = 0;
    bool alphaBlending = false;
    VkCullModeFlags cullMode = VK_CULL_MODE_NONE;
};

// Owning graphics pipeline for dynamic rendering. No vertex input (vertex
// pulling through buffer device addresses), no depth, the bindless texture set
// at set 0 and one push-constant range shared by the vertex and fragment
// stages.
class CPipeline {
public:
    CPipeline(const SContext& context, const SGraphicsPipelineDesc& desc);
    ~CPipeline();

    CPipeline(const CPipeline&) = delete;
    CPipeline& operator=(const CPipeline&) = delete;

    VkPipeline Get() const {
        return mPipeline;
    }
    VkPipelineLayout GetLayout() const {
        return mLayout;
    }

private:
    const SContext& mContext;
    VkPipeline mPipeline = VK_NULL_HANDLE;
    VkPipelineLayout mLayout = VK_NULL_HANDLE;
};

} // namespace Vulkan
