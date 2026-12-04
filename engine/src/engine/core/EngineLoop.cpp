#include "engine/core/EngineLoop.h"

#include <SDL3/SDL.h>

#include "engine/renderer/Window.h"
#include "engine/scene/AbstractScene.h"
#include "engine/system/System.h"
#include "engine/vulkan/VulkanContext.h"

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
    while (mInputs.Poll()) {
        auto currentTime = std::chrono::high_resolution_clock::now();
        // duration<float> keeps the fraction: duration_cast<seconds> rounded
        // every frame down to 0.
        const float deltaTime =
            std::chrono::duration<float>(currentTime - mLastFrameTime).count();
        mLastFrameTime = currentTime;

        mInputHandler.Update();
        GameLoop(deltaTime);
        if (mCurrentScene) {
            mCurrentScene->Update(deltaTime);
        }
        mUiRenderer.Prepare();
        mUiRenderer.Update();

        // The UI is drawn straight into the swapchain image (it used to go
        // through an offscreen target shown in an ImGui window).
        if (mWindow.BeginRender()) {
            if (mCurrentScene) {
                mWindow.Render(*mCurrentScene);
            }
            auto cmd =
                mSwapchain.GetCommandBuffer(mWindow.GetImageIndex().value());
            mUiRenderer.Render(cmd);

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
