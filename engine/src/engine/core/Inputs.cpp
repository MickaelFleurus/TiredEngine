#include "engine/core/Inputs.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_init.h>

#include "engine/renderer/Window.h"

namespace Core {

CInputs::CInputs() {
    SDL_InitSubSystem(SDL_INIT_EVENTS);
}

CInputs::~CInputs() {
    SDL_QuitSubSystem(SDL_INIT_EVENTS);
}

bool CInputs::Poll(const std::function<void(const SDL_Event&)>& onEvent) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (onEvent) {
            onEvent(e);
        }
        if (e.type == SDL_EVENT_QUIT) {
            return false;
        }
    }
    return true;
}

} // namespace Core