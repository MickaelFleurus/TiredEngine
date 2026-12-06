#pragma once

#include <chrono>

#include "engine/component/ComponentManager2.h"
#include "engine/core/Animation.h"
#include "engine/core/CameraManager.h"
#include "engine/core/EntityManager.h"
#include "engine/core/Inputs.h"
#include "engine/core/MeshFactory.h"
#include "engine/core/MeshManager.h"
#include "engine/font/FontHandler.h"
#include "engine/input/InputHandler.h"
#include "engine/material/MaterialFactory.h"
#include "engine/material/MaterialManager.h"
#include "engine/renderer/SpriteManager.h"
#include "engine/renderer/TextureManager.h"
#include "engine/renderer/UiRenderer.h"
#include "engine/renderer/Window.h"
#include "engine/thread/Pool.h"
#include "engine/vulkan/BufferHandler.h"
#include "engine/vulkan/VulkanRendering.h"

#ifdef EDITOR_MODE
#include "engine/debug/DebugUi.h"
#endif

namespace Vulkan {
struct SContext;
} // namespace Vulkan

namespace Scene {
class CAbstractScene;
class ISceneHandler;
} // namespace Scene

namespace System {
class CSystem;
}

class CAssetParser;

namespace Core {
class CEngineLoop {
public:
    CEngineLoop(System::CSystem& system, Vulkan::SContext& context,
                Vulkan::CSwapchain& swapchain);
    virtual ~CEngineLoop();

    void SetPendingScene(std::unique_ptr<Scene::CAbstractScene>&& scene);
    Scene::CAbstractScene* GetCurrentScene() const;

    bool Run();

    virtual void GameLoop(float deltaTime) = 0;

    const std::vector<SAnimationEvent>& GetAnimationEvents() const {
        return mAnimationEvents;
    }

protected:
    Thread::CPool mThreadPool;
    Vulkan::SContext& mContext;
    Vulkan::CSwapchain& mSwapchain;
    Vulkan::CVulkanRendering mVulkanRendering;
    CAssetParser& mAssetParser;
    Core::CCameraManager mCameraManager;
    Vulkan::CBufferHandler mBufferHandler;
    Vulkan::CPipelineFactory mPipelineFactory;

    Core::CMeshManager mMeshManager;
    Renderer::CTextureManager mTextureManager;
    Renderer::CSpriteManager mSpriteManager;
    Core::CTransformClipLibrary mTransformClips;
    std::vector<SAnimationEvent> mAnimationEvents;

    Font::CFontHandler mFontHandler;
    Component::CManager mComponentManager;
    CEntityManager mEntityManager;
    Renderer::CWindow mWindow;
    Renderer::CUiRenderer mUiRenderer;

    CInputs mInputs;
    Input::CInputHandler mInputHandler;
    std::unique_ptr<Scene::CAbstractScene> mCurrentScene;
    std::unique_ptr<Scene::CAbstractScene> mPendingScene;
    std::chrono::time_point<std::chrono::high_resolution_clock> mLastFrameTime;
    bool mInBackground{false};
#ifdef EDITOR_MODE
    std::unique_ptr<Debug::CDebugUi> mDebugUi;
#endif
};
} // namespace Core
