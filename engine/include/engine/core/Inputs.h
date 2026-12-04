#pragma once

#include <functional>

union SDL_Event;

namespace Core {
class CInputs {
public:
    CInputs();
    ~CInputs();

    bool Poll(const std::function<void(const SDL_Event&)>& onEvent = {});
};
} // namespace Core