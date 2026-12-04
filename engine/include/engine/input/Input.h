#pragma once

#include <array>
#include <cstddef>

namespace Input {

enum class EButton { Fire, Left, Right, Count };
enum class EButtonState { None, Pressed, Held, Released };

// Game buttons, sampled from the keyboard once per frame.
class CInput {
public:
    // Call once per frame, after the SDL events have been pumped.
    void Update();

    EButtonState GetState(EButton button) const;
    bool IsPressed(EButton button) const {
        return GetState(button) == EButtonState::Pressed;
    }
    bool IsHeld(EButton button) const {
        return GetState(button) == EButtonState::Held;
    }
    bool IsReleased(EButton button) const {
        return GetState(button) == EButtonState::Released;
    }

private:
    static constexpr std::size_t kCount =
        static_cast<std::size_t>(EButton::Count);
    std::array<bool, kCount> mCurrent{};
    std::array<bool, kCount> mPrevious{};
};

} // namespace Input
