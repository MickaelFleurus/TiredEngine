#include "engine/core/Engine.h"

#include <chrono>
#include <fstream>

#include <SDL3/SDL.h>
#include <nlohmann/json.hpp>

#include "engine/debug/AssetExplorerWidget.h"
#include "engine/debug/CanvasWidget.h"
#include "engine/debug/GameViewportWidget.h"
#include "engine/debug/InputStateWatcher.h"
#include "engine/debug/SpritesWidget.h"
#include "engine/debug/TexturesWidget.h"
#include "engine/utils/Logger.h"
#include "engine/utils/Paths.h"

namespace Core {

SConfig SConfig::Load(const std::filesystem::path& file) {
    SConfig config;
    std::ifstream stream(file);
    if (!stream) {
        LOG_WARNING("No config at {}, using defaults", file.string());
        return config;
    }
    try {
        const auto json = nlohmann::json::parse(stream);
        const auto parameters =
            json.value("parameter", nlohmann::json::object());
        const auto settings = json.value("settings", nlohmann::json::object());
        const auto resolution =
            settings.value("resolution", nlohmann::json::object());
        config.gameName = parameters.value("gameName", config.gameName);
        config.width = resolution.value("width", config.width);
        config.height = resolution.value("height", config.height);
        config.fullscreen = settings.value("fullscreen", config.fullscreen);
    } catch (const nlohmann::json::exception& error) {
        LOG_ERROR("Invalid config {}: {}", file.string(), error.what());
    }
    return config;
}

CEngine::SSdl::SSdl() {
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS)) {
        LOG_FATAL("SDL_Init failed: {}", SDL_GetError());
    }
}

CEngine::SSdl::~SSdl() {
    SDL_Quit();
}

namespace {
SDL_Window* OpenWindow(const SConfig& config) {
    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_VULKAN;
    if (config.fullscreen) {
        flags |= SDL_WINDOW_FULLSCREEN;
    }
    SDL_Window* window = SDL_CreateWindow(config.gameName.c_str(), config.width,
                                          config.height, flags);
    if (!window) {
        LOG_FATAL("SDL_CreateWindow failed: {}", SDL_GetError());
    }
    return window;
}

std::filesystem::path PrepareUserFolder(const std::string& gameName) {
    auto folder = Utils::GetUserFolder(gameName);
    Utils::Logger::Init(folder / "logs");
    return folder;
}
} // namespace

CEngine::CEngine(const SConfig& config)
    : mConfig(config)
    , mAssets(Utils::GetAssetsFolder())
    , mUserFolder(PrepareUserFolder(config.gameName))
    , mWindow(OpenWindow(config), &SDL_DestroyWindow)
    , mContext(mWindow.get(), config.gameName)
    , mSwapchain(mContext)
    , mGameTarget(mContext, mSwapchain.GetFormat(), mSwapchain.GetExtent())
    , mTextures(mContext)
    , mSprites(mTextures)
    , mFonts(mTextures, mUserFolder / "fonts")
    , mEntities(mComponents)
    , mSceneLoader(mEntities, mComponents)
    , mUiRenderer(mContext, mGameTarget.GetFormat(), mAssets / "shaders",
                  mComponents, mFonts, mSprites)
    , mEditor(mContext, mSwapchain, mTextures) {
    mSprites.LoadAtlases(mAssets / "sprites");
    mFonts.LoadFonts(mAssets);

    auto& previews = mEditor.GetTexturePreviews();
    mEditor.AddWidget<Debug::CGameViewportWidget>(true, mGameTarget);
    mEditor.AddWidget<Debug::CSceneHierarchy>(true, mEntities, mComponents,
                                              mSelection);
    mEditor.AddWidget<Debug::CEntityInspector>(true, mEntities, mComponents,
                                               mSelection);
    mEditor.AddWidget<Debug::CScenesWidget>(true, mSceneLoader,
                                            mAssets / "scene");
    mEditor.AddWidget<Debug::CAssetExplorerWidget>(true, mAssets);
    mEditor.AddWidget<Debug::CCanvasWidget>(false, mCanvas);
    mEditor.AddWidget<Debug::CInputStateWatcher>(false, mInput);
    mEditor.AddWidget<Debug::CTexturesWidget>(false, previews);
    mEditor.AddWidget<Debug::CSpritesWidget>(false, mSprites, previews);
}

CEngine::~CEngine() {
    vkDeviceWaitIdle(mContext.device);
    Utils::Logger::Shutdown();
}

void CEngine::Run(const std::function<void(float)>& update) {
    using Clock = std::chrono::steady_clock;
    auto lastFrame = Clock::now();

    for (bool running = true; running;) {
        for (SDL_Event event; SDL_PollEvent(&event);) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
            mEditor.HandleEvent(event);
        }
        mInput.Update();

        const auto now = Clock::now();
        const float deltaTime =
            std::chrono::duration<float>(now - lastFrame).count();
        lastFrame = now;
        if (update) {
            update(deltaTime);
        }

        RenderFrame();
    }
}

void CEngine::RenderFrame() {
    // Resizing waits for the GPU, so it happens before anything is recorded.
    mGameTarget.ApplyPendingResize();
    mEditor.BuildFrame();

    const auto frame = mSwapchain.BeginFrame();
    if (!frame) {
        SDL_Delay(10); // minimized or swapchain out of date
        return;
    }
    mUiRenderer.Prepare(frame->index, mCanvas);

    mGameTarget.BeginRendering(frame->cmd);
    mUiRenderer.Render(frame->cmd, frame->index);
    mGameTarget.EndRendering(frame->cmd);

    mSwapchain.BeginRendering(frame->cmd);
    mEditor.Render(frame->cmd);
    mSwapchain.EndRendering(frame->cmd);
    mSwapchain.EndFrame();
}

} // namespace Core
