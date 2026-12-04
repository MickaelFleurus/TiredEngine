#pragma once

#include "engine/debug/Widget.h"

namespace Debug {
class CTexturePreviews;

class CTexturesWidget : public IWidget {
public:
    explicit CTexturesWidget(CTexturePreviews& previews) : mPreviews(previews) {
    }

    const char* GetName() const override {
        return "Loaded Textures";
    }
    void Render() override;

private:
    CTexturePreviews& mPreviews;
};
} // namespace Debug
