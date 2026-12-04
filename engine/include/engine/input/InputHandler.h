#pragma once

#include "engine/input/InputWatcher.h"

union SDL_Event;

namespace Input {
class CInputHandler {
public:
    CInputHandler();
    void HandleEvent(SDL_Event* event);
    void Update(bool keyboardCaptured = false);
    void Swap();

private:
    CInputWatcher mInputStateWatcher;
};
} // namespace Input