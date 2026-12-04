#include "engine/input/Input.h"

#include <SDL3/SDL_keyboard.h>

namespace {
SDL_Scancode ToScancode(Input::EButton button) {
    switch (button) {
    case Input::EButton::Fire:
        return SDL_SCANCODE_SPACE;
    case Input::EButton::Left:
        return SDL_SCANCODE_LEFT;
    case Input::EButton::Right:
        return SDL_SCANCODE_RIGHT;
    default:
        return SDL_SCANCODE_UNKNOWN;
    }
}
} // namespace

namespace Input {

void CInput::Update() {
    mPrevious = mCurrent;
    const bool* keyboard = SDL_GetKeyboardState(nullptr);
    for (std::size_t i = 0; i < kCount; ++i) {
        mCurrent[i] = keyboard[ToScancode(static_cast<EButton>(i))];
    }
}

EButtonState CInput::GetState(EButton button) const {
    const auto i = static_cast<std::size_t>(button);
    if (mCurrent[i]) {
        return mPrevious[i] ? EButtonState::Held : EButtonState::Pressed;
    }
    return mPrevious[i] ? EButtonState::Released : EButtonState::None;
}

} // namespace Input
