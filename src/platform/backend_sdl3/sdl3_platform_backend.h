#ifndef PLATFORM_BACKEND_SDL3_SDL3_PLATFORM_BACKEND_H
#define PLATFORM_BACKEND_SDL3_SDL3_PLATFORM_BACKEND_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"
#include "platform/platform_window.h"

typedef struct Sdl3PlatformBackend Sdl3PlatformBackend;

ENGINE_NODISCARD EngineResult sdl3_platform_backend_create(
    Allocator *allocator,
    Sdl3PlatformBackend **out_backend);

ENGINE_NODISCARD EngineResult sdl3_platform_backend_destroy(
    Sdl3PlatformBackend *backend);

PlatformBackendVTable sdl3_platform_backend_vtable(void);

#endif
