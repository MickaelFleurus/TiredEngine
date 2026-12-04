#define VMA_IMPLEMENTATION
#include <engine/core/Engine.h>
#include <engine/utils/Paths.h>
#include <vk_mem_alloc.h>

int main(int, char**) {
    const auto config =
        Core::SConfig::Load(Utils::GetAssetsFolder() / "system_config.json");
    Core::CEngine engine(config);
    engine.GetSceneLoader().Load(Utils::GetAssetsFolder() / "scene" /
                                 "debug.json");

    engine.Run([&](float /*deltaTime*/) {
        // Game update goes here, e.g.
        // if (engine.GetInput().IsPressed(Input::EButton::Fire)) { ... }
    });
    return 0;
}
