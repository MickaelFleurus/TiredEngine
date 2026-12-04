#include "engine/renderer/UiRenderer.h"

#include <cmath>
#include <span>

#include <glm/gtc/constants.hpp>

#include "engine/component/ComponentManager.h"
#include "engine/component/Components.h"
#include "engine/core/Canvas.h"
#include "engine/font/FontHandler.h"
#include "engine/renderer/SpriteManager.h"
#include "engine/utils/Logger.h"
#include "engine/vulkan/Context.h"

namespace {

constexpr std::size_t kMaxInstances = 16384;

// Rotation of `q` around the screen axis (Z), in (-pi, pi].
float ScreenRotation(const glm::quat& q) {
    if (std::sqrt(q.w * q.w + q.z * q.z) < 1e-6f) {
        return 0.0f;
    }
    float angle = 2.0f * std::atan2(q.z, q.w);
    if (angle > glm::pi<float>()) {
        angle -= glm::two_pi<float>();
    } else if (angle <= -glm::pi<float>()) {
        angle += glm::two_pi<float>();
    }
    return angle;
}

void AppendText(const Component::SText& text, glm::vec2 penStart,
                const Font::CPolice& police,
                std::vector<Renderer::SScreenQuadInstance>& out) {
    const float size = text.fontSize;
    glm::vec2 pen = penStart;
    for (const char c : text.content) { // ASCII only
        if (c == '\n') {
            pen.x = penStart.x;
            pen.y += static_cast<float>(police.metrics.lineHeight) * size;
            continue;
        }
        const Font::SGlyph* glyph = police.GetGlyph(c);
        if (!glyph) {
            continue;
        }
        if (c != ' ') {
            // Glyph bounds are y-up em units; the screen is y-down.
            out.push_back({
                .posMin = {pen.x + glyph->planeBounds.x * size,
                           pen.y - glyph->planeBounds.w * size},
                .posMax = {pen.x + glyph->planeBounds.z * size,
                           pen.y - glyph->planeBounds.y * size},
                .uvMin = glyph->uvMin,
                .uvMax = glyph->uvMax,
                .color = text.color,
                .texIndex = police.textureIndex,
                .isText = 1,
            });
        }
        pen.x += glyph->advance * size;
    }
}

std::optional<Renderer::SScreenQuadInstance>
MakeSpriteQuad(const Component::SSprite& sprite,
               const Component::SLocalTransform& transform,
               const Renderer::CSpriteManager& sprites) {
    const auto info = sprites.GetSpriteInfo(sprite.spriteName);
    if (!info) {
        return std::nullopt;
    }

    // Size: natural pixel size, overridden per axis by sprite.size > 0.
    const glm::vec2 natural = info->pixelSize;
    glm::vec2 size = natural;
    const bool hasWidth = sprite.size.x > 0.0f;
    const bool hasHeight = sprite.size.y > 0.0f;
    if (sprite.maintainAspectRatio) {
        if (hasWidth && hasHeight) {
            size = natural * std::min(sprite.size.x / natural.x,
                                      sprite.size.y / natural.y);
        } else if (hasWidth) {
            size = natural * (sprite.size.x / natural.x);
        } else if (hasHeight) {
            size = natural * (sprite.size.y / natural.y);
        }
    } else {
        size.x = hasWidth ? sprite.size.x : size.x;
        size.y = hasHeight ? sprite.size.y : size.y;
    }
    size *= glm::vec2(transform.scale);

    const glm::vec2 position(transform.position);
    return Renderer::SScreenQuadInstance{
        .posMin = position,
        .posMax = position + size,
        .uvMin = info->uvMin,
        .uvMax = info->uvMax,
        .color = sprite.color,
        .anchor = sprite.anchor,
        .texIndex = info->textureIndex,
        .isText = 0,
        .rotation = ScreenRotation(transform.rotation),
    };
}

} // namespace

namespace Renderer {

CUiRenderer::CUiRenderer(const Vulkan::SContext& context, VkFormat colorFormat,
                         const std::filesystem::path& shaderFolder,
                         Component::CManager& components,
                         const Font::CFontHandler& fonts,
                         const CSpriteManager& sprites)
    : mContext(context)
    , mComponents(components)
    , mFonts(fonts)
    , mSprites(sprites)
    , mPipeline(context, {.shaderBase = shaderFolder / "UIShader",
                          .colorFormat = colorFormat,
                          .pushConstantSize = sizeof(SPushConstants),
                          .alphaBlending = true}) {
    for (auto& buffer : mInstanceBuffers) {
        buffer = Vulkan::CBuffer(context,
                                 kMaxInstances * sizeof(SScreenQuadInstance),
                                 VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
                                     VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
                                 Vulkan::EMemory::CpuToGpu);
    }
}

void CUiRenderer::Prepare(uint32_t frameIndex, const Core::SCanvas& canvas) {
    mCanvasSize = canvas.GetSize();
    mInstances.clear();

    mComponents.ForEach<Component::SText, Component::SLocalTransform>(
        [&](Core::SEntity, const Component::SText& text,
            const Component::SLocalTransform& transform) {
            if (const Font::CPolice* police = mFonts.GetPolice(text.fontName)) {
                AppendText(text, glm::vec2(transform.position), *police,
                           mInstances);
            }
        });
    mComponents.ForEach<Component::SSprite, Component::SLocalTransform>(
        [&](Core::SEntity, const Component::SSprite& sprite,
            const Component::SLocalTransform& transform) {
            if (auto quad = MakeSpriteQuad(sprite, transform, mSprites)) {
                mInstances.push_back(*quad);
            }
        });

    if (mInstances.size() > kMaxInstances) {
        LOG_WARNING("{} UI quads, only the first {} are drawn",
                    mInstances.size(), kMaxInstances);
    }
    mInstanceCounts[frameIndex] =
        static_cast<uint32_t>(mInstanceBuffers[frameIndex].Write(
            std::span<const SScreenQuadInstance>(mInstances)));
}

void CUiRenderer::Render(VkCommandBuffer cmd, uint32_t frameIndex) {
    if (mInstanceCounts[frameIndex] == 0) {
        return;
    }
    const SPushConstants pushConstants{
        .instances = mInstanceBuffers[frameIndex].GetDeviceAddress(),
        .screenSize = mCanvasSize,
    };
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, mPipeline.Get());
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                            mPipeline.GetLayout(), 0, 1,
                            &mContext.bindlessTextureSet, 0, nullptr);
    vkCmdPushConstants(cmd, mPipeline.GetLayout(),
                       VK_SHADER_STAGE_VERTEX_BIT |
                           VK_SHADER_STAGE_FRAGMENT_BIT,
                       0, sizeof(pushConstants), &pushConstants);
    vkCmdDraw(cmd, 6, mInstanceCounts[frameIndex], 0, 0);
}

} // namespace Renderer
