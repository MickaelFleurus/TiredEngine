#pragma once

#include <string>

#include "engine/debug/Widget.h"

namespace Renderer {
class CSpriteManager;
}

namespace Debug {
class CTexturePreviews;

class CSpritesWidget : public IWidget {
public:
    CSpritesWidget(const Renderer::CSpriteManager& sprites,
                   CTexturePreviews& previews)
        : mSprites(sprites), mPreviews(previews) {
    }

    const char* GetName() const override {
        return "Loaded Sprites";
    }
    void Render() override;

private:
    const Renderer::CSpriteManager& mSprites;
    CTexturePreviews& mPreviews;
    std::string mFilter;
};
} // namespace Debug
