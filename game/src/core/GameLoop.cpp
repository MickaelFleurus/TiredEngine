#include "core/GameLoop.h"

#include "engine/system/System.h"

#ifdef EDITOR_MODE
#include "engine/debug/ScenePanel.h"
#endif

namespace Core {
CGameLoop::CGameLoop(System::CSystem& system, Vulkan::SContext& context,
                     Vulkan::CSwapchain& swapchain)
    : CEngineLoop(system, context, swapchain)
    , mSceneHandler(*this, system)
    , mSceneLoader(*this, system.GetFileHandler(), mEntityManager,
                   mComponentManager, system) {
    mFontHandler.LoadAllThePolices();
    mSceneLoader.LoadSceneFromFile(std::format(
        "{}/debug.json", system.GetFileHandler().GetAssetsFolder("scene")));
#ifdef EDITOR_MODE
    mDebugUi->AddPanel<Debug::CScenePanel>(mSceneLoader);
#endif
}

void CGameLoop::GameLoop(float deltaTime) {
    // Game-specific update logic goes here
}
} // namespace Core
