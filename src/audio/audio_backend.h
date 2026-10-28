#ifndef AUDIO_AUDIO_BACKEND_H
#define AUDIO_AUDIO_BACKEND_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "audio/audio_defs.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"

typedef struct AudioSpec {
    uint32_t sample_rate;
    uint32_t channels;
    uint32_t buffer_frames;
} AudioSpec;

typedef struct AudioBackendVTable {
    EngineResult (*init)(void *user_data, const AudioSpec *spec);
    EngineResult (*shutdown)(void *user_data);
    EngineResult (*submit_pcm_float32)(
        void *user_data,
        const float *interleaved_samples,
        size_t frame_count);
    size_t (*get_queued_frames)(void *user_data);
    EngineResult (*pause)(void *user_data);
    EngineResult (*resume)(void *user_data);
} AudioBackendVTable;

typedef struct AudioBackend {
    AudioBackendVTable vtable;
    void *backend_user_data;
    AudioSpec spec;
    bool is_active;
} AudioBackend;

AudioSpec audio_spec_default(void);

ENGINE_NODISCARD EngineResult audio_backend_init(
    AudioBackend *backend,
    const AudioBackendVTable *vtable,
    void *backend_user_data,
    const AudioSpec *spec);

ENGINE_NODISCARD EngineResult audio_backend_shutdown(
    AudioBackend *backend);

ENGINE_NODISCARD EngineResult audio_backend_submit_frames(
    AudioBackend *backend,
    const float *interleaved_samples,
    size_t frame_count);

size_t audio_backend_queued_frames(
    const AudioBackend *backend);

ENGINE_NODISCARD EngineResult audio_backend_pause(
    AudioBackend *backend);

ENGINE_NODISCARD EngineResult audio_backend_resume(
    AudioBackend *backend);

#endif
