#pragma once

#include "engine/debug/Widget.h"

namespace Input {
class CInput;
}

namespace Debug {
class CInputStateWatcher : public IWidget {
public:
    explicit CInputStateWatcher(const Input::CInput& input) : mInput(input) {
    }

    const char* GetName() const override {
        return "Input State Watcher";
    }
    void Render() override;

private:
    const Input::CInput& mInput;
};
} // namespace Debug
