#pragma once

#include <filesystem>
#include <functional>
#include <memory>
#include <string>

#include "engine/component/ComponentManager.h"
#include "engine/core/Canvas.h"
#include "engine/core/EntityManager.h"
#include "engine/debug/Editor.h"
#include "engine/debug/SceneHierarchy.h"
#include "engine/font/FontHandler.h"
#include "engine/input/Input.h"
#include "engine/renderer/SpriteManager.h"
#include "engine/renderer/TextureManager.h"
#include "engine/renderer/UiRenderer.h"
#include "engine/scene/SceneLoader.h"
#include "engine/vulkan/Context.h"
#include "engine/vulkan/RenderTarget.h"
#include "engine/vulkan/Swapchain.h"

struct SDL_Window;

namespace Core {

// Read from assets/system_config.json.
struct SConfig {
    std::string gameName = "TiredEngine";
    int width = 1280;
    int height = 720;
    bool fullscreen = false;

    static SConfig Load(const std::filesystem::path& file);
};

// Owns every engine system. Members are declared in initialization order and
// destroyed in reverse.
class CEngine {
public:
    explicit CEngine(const SConfig& config);
    ~CEngine();

    CEngine(const CEngine&) = delete;
    CEngine& operator=(const CEngine&) = delete;

    // Runs until the window is closed. `update` is called once per frame with
    // the frame time in seconds.
    void Run(const std::function<void(float)>& update = {});

    CEntityManager& GetEntities() {
        return mEntities;
    }
    Component::CManager& GetComponents() {
        return mComponents;
    }
    Scene::CSceneLoader& GetSceneLoader() {
        return mSceneLoader;
    }
    const Input::CInput& GetInput() const {
        return mInput;
    }
    SCanvas& GetCanvas() {
        return mCanvas;
    }
    Debug::CEditor& GetEditor() {
        return mEditor;
    }

private:
    struct SSdl {
        SSdl();
        ~SSdl();
    };
    using WindowPtr = std::unique_ptr<SDL_Window, void (*)(SDL_Window*)>;

    void RenderFrame();

    const SConfig mConfig;
    const std::filesystem::path mAssets;
    const std::filesystem::path mUserFolder;
    SSdl mSdl;
    WindowPtr mWindow;

    Vulkan::SContext mContext;
    Vulkan::CSwapchain mSwapchain;
    Vulkan::CRenderTarget mGameTarget;

    Renderer::CTextureManager mTextures;
    Renderer::CSpriteManager mSprites;
    Font::CFontHandler mFonts;

    Component::CManager mComponents;
    CEntityManager mEntities;
    Scene::CSceneLoader mSceneLoader;
    SCanvas mCanvas;
    Input::CInput mInput;

    Renderer::CUiRenderer mUiRenderer;

    Debug::SEntitySelection mSelection;
    Debug::CEditor mEditor;
};

} // namespace Core
