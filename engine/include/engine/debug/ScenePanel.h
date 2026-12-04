#pragma once

#include <string>

#include "engine/debug/IPanel.h"

namespace Scene {
class CSceneLoader;
}

namespace Debug {
class CScenePanel : public IPanel {
public:
    explicit CScenePanel(Scene::CSceneLoader& sceneLoader);

    const char* GetName() const override {
        return "Scene";
    }
    void Draw() override;

private:
    Scene::CSceneLoader& mSceneLoader;
    std::string mStatus;
};
} // namespace Debug
