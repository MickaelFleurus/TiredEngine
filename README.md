# TiredEngine

A small C++23 game engine on Vulkan 1.3 (dynamic rendering, bindless
textures, buffer device addresses), SDL3 and Dear ImGui.

## Frame

`Core::CEngine::Run` does, every frame:

1. Pump SDL events (editor first), sample `Input::CInput`.
2. Call the game's update callback.
3. `Debug::CEditor::BuildFrame` builds the ImGui UI.
4. `Vulkan::CSwapchain::BeginFrame` waits for a free frame slot
   (`kFramesInFlight` = 2) and acquires an image.
5. `Renderer::CUiRenderer` turns every `SText`/`SSprite` entity into quads in
   that slot's instance buffer and draws them into `Vulkan::CRenderTarget`.
6. The editor is drawn into the swapchain; the render target is shown in its
   "Game View" window.

## Layout (`engine/include/engine`)

| Folder      | What lives there |
|-------------|------------------|
| `vulkan/`   | `SContext` (instance, device, one graphics queue, VMA, bindless set, `ImmediateSubmit`), `CSwapchain` (+ frame sync), `CBuffer`, `CPipeline`, `CRenderTarget` |
| `renderer/` | `CTextureManager` (index = bindless slot), `CSpriteManager` (TiredPacker atlases), `CUiRenderer` |
| `font/`     | MSDF font baking (cached in the user folder) |
| `core/`     | `CEngine`, `CEntityManager`, `SCanvas` |
| `component/`| `CManager` (sparse-set pools, `ForEach`) and the built-in components in `Components.h` |
| `scene/`    | `CSceneLoader`: scene JSON <-> entities |
| `debug/`    | `CEditor` and its widgets |
| `input/`, `utils/` | Keyboard buttons, logger, paths |

## Adding a component

1. Declare it in `component/Components.h`.
2. Load and save it in `scene/SceneLoader.cpp` (unknown components already
   round-trip untouched).
3. Optionally edit it in `CEntityInspector` (`debug/SceneHierarchy.cpp`).

## Tests

`angine_tests` covers the ECS and the scene loader and needs no GPU.
