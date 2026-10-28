#ifndef AUDIO_BACKEND_MOCK_MOCK_AUDIO_BACKEND_H
#define AUDIO_BACKEND_MOCK_MOCK_AUDIO_BACKEND_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "audio/audio_backend.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"

typedef struct MockAudioBackend MockAudioBackend;

ENGINE_NODISCARD EngineResult mock_audio_backend_create(
    Allocator *allocator,
    MockAudioBackend **out_backend);

ENGINE_NODISCARD EngineResult mock_audio_backend_destroy(
    MockAudioBackend *backend);

AudioBackendVTable mock_audio_backend_vtable(void);

size_t mock_audio_backend_submitted_frame_count(
    const MockAudioBackend *backend);

float mock_audio_backend_get_sample(
    const MockAudioBackend *backend,
    size_t sample_index);

void mock_audio_backend_clear(
    MockAudioBackend *backend);

bool mock_audio_backend_is_paused(
    const MockAudioBackend *backend);

#endif
