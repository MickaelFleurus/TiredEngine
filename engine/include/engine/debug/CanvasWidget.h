#pragma once

#include "engine/debug/Widget.h"

namespace Core {
struct SCanvas;
}

namespace Debug {
class CCanvasWidget : public IWidget {
public:
    explicit CCanvasWidget(Core::SCanvas& canvas) : mCanvas(canvas) {
    }

    const char* GetName() const override {
        return "UI Canvas";
    }
    void Render() override;

private:
    Core::SCanvas& mCanvas;
};
} // namespace Debug
