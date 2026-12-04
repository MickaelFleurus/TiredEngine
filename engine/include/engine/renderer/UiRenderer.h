#pragma once

#include <array>
#include <filesystem>
#include <vector>

#include <glm/vec2.hpp>
#include <glm/vec4.hpp>
#include <vulkan/vulkan.h>

#include "engine/vulkan/Buffer.h"
#include "engine/vulkan/Pipeline.h"
#include "engine/vulkan/Swapchain.h"

namespace Component {
class CManager;
}
namespace Core {
struct SCanvas;
}
namespace Font {
class CFontHandler;
}

namespace Renderer {
class CSpriteManager;

// One screen-space quad (sprite or MSDF glyph). Must match UIShader.vert.
struct alignas(16) SScreenQuadInstance {
    glm::vec2 posMin, posMax;
    glm::vec2 uvMin, uvMax;
    glm::vec4 color;
    glm::vec2 scale{1.0f, 1.0f};
    glm::vec2 anchor{0.5f, 0.5f};
    uint32_t texIndex = 0;
    uint32_t isText = 0;
    float rotation = 0.0f;
    uint32_t _pad = 0;
};

// Draws every entity with a transform and an SSprite or SText component as
// instanced quads, in a single draw call.
class CUiRenderer {
public:
    CUiRenderer(const Vulkan::SContext& context, VkFormat colorFormat,
                const std::filesystem::path& shaderFolder,
                Component::CManager& components,
                const Font::CFontHandler& fonts, const CSpriteManager& sprites);

    // Builds this frame's quads and uploads them into the frame slot's buffer.
    void Prepare(uint32_t frameIndex, const Core::SCanvas& canvas);
    // Records the draw. Must be inside a rendering scope with `colorFormat`.
    void Render(VkCommandBuffer cmd, uint32_t frameIndex);

private:
    struct SPushConstants {
        VkDeviceAddress instances;
        glm::vec2 screenSize;
        float msdfPxRange = 2.0f;
        float _pad = 0.0f;
    };

    const Vulkan::SContext& mContext;
    Component::CManager& mComponents;
    const Font::CFontHandler& mFonts;
    const CSpriteManager& mSprites;

    Vulkan::CPipeline mPipeline;
    std::array<Vulkan::CBuffer, Vulkan::kFramesInFlight> mInstanceBuffers;
    std::array<uint32_t, Vulkan::kFramesInFlight> mInstanceCounts{};
    std::vector<SScreenQuadInstance> mInstances; // scratch, reused every frame
    glm::vec2 mCanvasSize{1.0f};
};

} // namespace Renderer
