#ifndef AUDIO_BACKEND_SDL3_SDL3_AUDIO_BACKEND_H
#define AUDIO_BACKEND_SDL3_SDL3_AUDIO_BACKEND_H

#include "audio/audio_backend.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"

typedef struct Sdl3AudioBackend Sdl3AudioBackend;

ENGINE_NODISCARD EngineResult sdl3_audio_backend_create(
    Allocator *allocator,
    Sdl3AudioBackend **out_backend);

ENGINE_NODISCARD EngineResult sdl3_audio_backend_destroy(
    Sdl3AudioBackend *backend);

AudioBackendVTable sdl3_audio_backend_vtable(void);

#endif
