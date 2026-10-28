#include "audio/backend_sdl3/sdl3_audio_backend.h"
#include <SDL3/SDL.h>
#include <string.h>
#include "audio/audio_defs.h"
#include "core/core_defs.h"
#include "memory/memory_defs.h"

struct Sdl3AudioBackend {
    Allocator *allocator;
    SDL_AudioStream *stream;
    AudioSpec spec;
    bool initialized;
};

static EngineResult sdl3_audio_init(void *user_data, const AudioSpec *spec)
{
    Sdl3AudioBackend *b = (Sdl3AudioBackend *)user_data;
    SDL_AudioSpec sdl_spec = {0};

    if (b == NULL || spec == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!b->initialized) {
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
            return ENGINE_RESULT_ERR_PLATFORM_BACKEND_FAILURE;
        }
        b->initialized = true;
    }
    b->spec = *spec;
    sdl_spec.format = SDL_AUDIO_F32;
    sdl_spec.channels = (int)spec->channels;
    sdl_spec.freq = (int)spec->sample_rate;

    b->stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &sdl_spec, NULL, NULL);
    if (b->stream == NULL) {
        return ENGINE_RESULT_ERR_PLATFORM_BACKEND_FAILURE;
    }
    if (!SDL_ResumeAudioStreamDevice(b->stream)) {
        SDL_DestroyAudioStream(b->stream);
        b->stream = NULL;
        return ENGINE_RESULT_ERR_PLATFORM_BACKEND_FAILURE;
    }
    return ENGINE_RESULT_OK;
}

static EngineResult sdl3_audio_shutdown(void *user_data)
{
    Sdl3AudioBackend *b = (Sdl3AudioBackend *)user_data;
    if (b == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (b->stream != NULL) {
        SDL_DestroyAudioStream(b->stream);
        b->stream = NULL;
    }
    if (b->initialized) {
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        b->initialized = false;
    }
    return ENGINE_RESULT_OK;
}

static EngineResult sdl3_audio_submit(void *user_data, const float *samples, size_t frame_count)
{
    Sdl3AudioBackend *b = (Sdl3AudioBackend *)user_data;
    size_t byte_count = SIZE_ZERO;

    if (b == NULL || b->stream == NULL || samples == NULL || frame_count == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    byte_count = frame_count * (size_t)b->spec.channels * sizeof(float);
    if (!SDL_PutAudioStreamData(b->stream, samples, (int)byte_count)) {
        return ENGINE_RESULT_ERR_PLATFORM_BACKEND_FAILURE;
    }
    return ENGINE_RESULT_OK;
}

static size_t sdl3_audio_queued(void *user_data)
{
    Sdl3AudioBackend *b = (Sdl3AudioBackend *)user_data;
    int queued_bytes = I32_ZERO;
    size_t frame_bytes = SIZE_ZERO;

    if (b == NULL || b->stream == NULL || b->spec.channels == U32_ZERO) {
        return SIZE_ZERO;
    }
    queued_bytes = SDL_GetAudioStreamQueued(b->stream);
    if (queued_bytes <= I32_ZERO) {
        return SIZE_ZERO;
    }
    frame_bytes = (size_t)b->spec.channels * sizeof(float);
    return (size_t)queued_bytes / frame_bytes;
}

static EngineResult sdl3_audio_pause(void *user_data)
{
    Sdl3AudioBackend *b = (Sdl3AudioBackend *)user_data;
    if (b == NULL || b->stream == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!SDL_PauseAudioStreamDevice(b->stream)) {
        return ENGINE_RESULT_ERR_PLATFORM_BACKEND_FAILURE;
    }
    return ENGINE_RESULT_OK;
}

static EngineResult sdl3_audio_resume(void *user_data)
{
    Sdl3AudioBackend *b = (Sdl3AudioBackend *)user_data;
    if (b == NULL || b->stream == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!SDL_ResumeAudioStreamDevice(b->stream)) {
        return ENGINE_RESULT_ERR_PLATFORM_BACKEND_FAILURE;
    }
    return ENGINE_RESULT_OK;
}

AudioBackendVTable sdl3_audio_backend_vtable(void)
{
    AudioBackendVTable vt = {0};
    vt.init = sdl3_audio_init;
    vt.shutdown = sdl3_audio_shutdown;
    vt.submit_pcm_float32 = sdl3_audio_submit;
    vt.get_queued_frames = sdl3_audio_queued;
    vt.pause = sdl3_audio_pause;
    vt.resume = sdl3_audio_resume;
    return vt;
}

EngineResult sdl3_audio_backend_create(Allocator *allocator, Sdl3AudioBackend **out_backend)
{
    Sdl3AudioBackend *b = NULL;
    EngineResult status = ENGINE_RESULT_OK;

    if (allocator == NULL || out_backend == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    status = allocator_alloc_zeroed(allocator, sizeof(Sdl3AudioBackend), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&b);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    b->allocator = allocator;
    *out_backend = b;
    return ENGINE_RESULT_OK;
}

EngineResult sdl3_audio_backend_destroy(Sdl3AudioBackend *backend)
{
    Allocator *allocator = NULL;
    if (backend == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    allocator = backend->allocator;
    if (backend->stream != NULL) {
        SDL_DestroyAudioStream(backend->stream);
        backend->stream = NULL;
    }
    if (backend->initialized) {
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        backend->initialized = false;
    }
    return allocator_free(allocator, backend, sizeof(Sdl3AudioBackend));
}
