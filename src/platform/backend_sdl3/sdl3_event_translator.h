#ifndef PLATFORM_BACKEND_SDL3_SDL3_EVENT_TRANSLATOR_H
#define PLATFORM_BACKEND_SDL3_SDL3_EVENT_TRANSLATOR_H

#include <stdbool.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_scancode.h>
#include "platform/platform_defs.h"
#include "platform/platform_events.h"

PlatformScancode sdl3_event_translate_scancode(SDL_Scancode sdl_scancode);

bool sdl3_event_translate(
    const SDL_Event *sdl_event,
    PlatformEvent *out_platform_event);

#endif
