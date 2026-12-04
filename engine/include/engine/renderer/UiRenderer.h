#pragma once

#include <utility>
#include <vector>

#include "engine/core/DataTypes.h"
#include "engine/renderer/MaterialStructures.h"

namespace Core {
class CEntityManager;
class CCameraUI;
} // namespace Core

namespace Vulkan {
class CHostBuffer;
class CPipelineFactory;
struct SContext;
} // namespace Vulkan

namespace Component {
class CManager;
}

namespace Font {
class CFontHandler;
}

namespace System {
class CSystem;
}

namespace Utils {
class CFileHandler;
}

namespace Renderer {
class CTextureManager;
class CSpriteManager;

class CUiRenderer {
public:
    explicit CUiRenderer(const Vulkan::SContext& context,
                         Component::CManager& componentManager,
                         Font::CFontHandler& fontHandler,
                         Renderer::CTextureManager& textureManager,
                         Renderer::CSpriteManager& spriteManager,
                         System::CSystem& system,
                         Vulkan::CHostBuffer& instanceBuffer,
                         Vulkan::CPipelineFactory& pipelineFactory,
                         Core::CEntityManager& entityManager,
                         Core::CCameraUI& uiCamera);

    void Prepare();
    void Update();
    void Render(VkCommandBuffer cmd);

private:
    Component::CManager& mComponentManager;
    Font::CFontHandler& mFontHandler;
    Renderer::CTextureManager& mTextureManager;
    Renderer::CSpriteManager& mSpriteManager;
    std::vector<Core::SScreenQuadInstance> mInstances;
    std::vector<std::pair<float, Core::SScreenQuadInstance>> mKeyedQuads;
    Core::PC::SUiPushConstants mPushConstants;
    Vulkan::CHostBuffer& mInstanceBuffer;
    Renderer::SPipelineDescriptors mUiPipelineDescriptors;
    const Vulkan::SContext& mContext;
    Core::CEntityManager& mEntityManager;
    Core::CCameraUI& mUiCamera;
};

} // namespace Renderer
