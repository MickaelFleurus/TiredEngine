#include "engine/core/EngineLoop.h"

#include <SDL3/SDL.h>

#include "engine/core/Animation.h"
#include "engine/core/TransformSystem.h"
#include "engine/renderer/Window.h"
#include "engine/scene/AbstractScene.h"
#include "engine/system/System.h"
#include "engine/vulkan/VulkanContext.h"

#ifdef EDITOR_MODE
#include "engine/debug/EntityPanel.h"
#include "engine/debug/StatsPanel.h"
#endif

namespace Core {

CEngineLoop::CEngineLoop(System::CSystem& system, Vulkan::SContext& context,
                         Vulkan::CSwapchain& swapchain)
    : mContext(context)
    , mSwapchain(swapchain)
    , mVulkanRendering(context, swapchain)
    , mAssetParser(system.GetAssetParser())
    , mCameraManager(system.GetFileHandler())
    , mBufferHandler(mContext)
    , mPipelineFactory(mContext, mSwapchain)
    , mTextureManager(context, swapchain, mVulkanRendering, mBufferHandler,
                      system.GetFileHandler(), mAssetParser)
    , mSpriteManager(system.GetAssetParser(), system.GetFileHandler(),
                     mTextureManager)
    , mFontHandler(system.GetFileHandler(), mThreadPool, mAssetParser,
                   mTextureManager)
    , mEntityManager(mComponentManager)
    , mWindow(system, context, swapchain, mVulkanRendering, mBufferHandler,
              mCameraManager)
    , mUiRenderer(context, mComponentManager, mFontHandler, mTextureManager,
                  mSpriteManager, system, mBufferHandler.GetUiInstancesBuffer(),
                  mPipelineFactory, mEntityManager,
                  mCameraManager.GetCameraUI())
    , mInputs()
    , mLastFrameTime(std::chrono::high_resolution_clock::now()) {
    mTransformClips.LoadFolder(
        system.GetFileHandler().GetAssetsFolder("motions"),
        Core::ParseTransformClip);
#ifdef EDITOR_MODE
    mDebugUi = std::make_unique<Debug::CDebugUi>(context, swapchain);
    mDebugUi->AddPanel<Debug::CStatsPanel>(mEntityManager, mComponentManager);
    mDebugUi->AddPanel<Debug::CEntityPanel>(
        mEntityManager, mComponentManager, mSpriteManager, mTransformClips,
        mFontHandler, system.GetFileHandler(), mAnimationEvents);
#endif
}

CEngineLoop::~CEngineLoop() = default;

void CEngineLoop::SetPendingScene(
    std::unique_ptr<Scene::CAbstractScene>&& scene) {
    mPendingScene.swap(scene);
}

Scene::CAbstractScene* CEngineLoop::GetCurrentScene() const {
    return mCurrentScene.get();
}

bool CEngineLoop::Run() {
    mSpriteManager.Load();
#ifdef EDITOR_MODE
    const auto onEvent = [this](const SDL_Event& e) {
        mDebugUi->HandleEvent(e);
    };
#else
    const std::function<void(const SDL_Event&)> onEvent;
#endif
    while (mInputs.Poll(onEvent)) {
        auto currentTime = std::chrono::high_resolution_clock::now();
        const float deltaTime =
            std::chrono::duration<float>(currentTime - mLastFrameTime).count();
        mLastFrameTime = currentTime;

#ifdef EDITOR_MODE
        mInputHandler.Update(mDebugUi->WantsKeyboard());
#else
        mInputHandler.Update();
#endif
        GameLoop(deltaTime);
        if (mCurrentScene) {
            mCurrentScene->Update(deltaTime);
        }
        mAnimationEvents.clear();
        UpdateSpriteAnimations(mComponentManager,
                               mSpriteManager.GetAnimations(), deltaTime,
                               mAnimationEvents);
        UpdateTransformAnimations(mComponentManager, mTransformClips,
                                  deltaTime, mAnimationEvents);
        UpdateWorldTransforms(mEntityManager, mComponentManager);
        mUiRenderer.Prepare();
        mUiRenderer.Update();
#ifdef EDITOR_MODE
        mDebugUi->BuildFrame();
#endif

        if (mWindow.BeginRender()) {
            if (mCurrentScene) {
                mWindow.Render(*mCurrentScene);
            }
            auto cmd =
                mSwapchain.GetCommandBuffer(mWindow.GetImageIndex().value());
            mUiRenderer.Render(cmd);
#ifdef EDITOR_MODE
            mDebugUi->Render(cmd);
#endif

            mWindow.EndRender();
        }
        if (mPendingScene) {
            if (mCurrentScene) {
                mCurrentScene->Unload();
            }

            mPendingScene->Load();

            mCurrentScene.swap(mPendingScene);
            mPendingScene.reset();
        }
        mInputHandler.Swap();
        mAssetParser.CheckAndUpdateAssets();
    }
    return true;
}

} // namespace Core
