#include "audio/audio_backend.h"
#include <string.h>
#include "audio/audio_defs.h"
#include "core/core_defs.h"

AudioSpec audio_spec_default(void)
{
    AudioSpec spec = {0};
    spec.sample_rate = AUDIO_SAMPLE_RATE_DEFAULT;
    spec.channels = AUDIO_CHANNELS_DEFAULT;
    spec.buffer_frames = AUDIO_BUFFER_FRAMES_DEFAULT;
    return spec;
}

EngineResult audio_backend_init(
    AudioBackend *backend,
    const AudioBackendVTable *vtable,
    void *backend_user_data,
    const AudioSpec *spec)
{
    EngineResult status = ENGINE_RESULT_OK;
    if (backend == NULL || vtable == NULL || spec == NULL ||
        vtable->init == NULL || vtable->shutdown == NULL || vtable->submit_pcm_float32 == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (spec->sample_rate == U32_ZERO || spec->channels == U32_ZERO || spec->buffer_frames == U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *backend = (AudioBackend)CORE_ZERO_INIT;
    backend->vtable = *vtable;
    backend->backend_user_data = backend_user_data;
    backend->spec = *spec;

    status = vtable->init(backend_user_data, spec);
    if (status == ENGINE_RESULT_OK) {
        backend->is_active = true;
    }
    return status;
}

EngineResult audio_backend_shutdown(AudioBackend *backend)
{
    EngineResult status = ENGINE_RESULT_OK;
    if (backend == NULL || backend->vtable.shutdown == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (backend->is_active) {
        status = backend->vtable.shutdown(backend->backend_user_data);
        backend->is_active = false;
    }
    return status;
}

EngineResult audio_backend_submit_frames(
    AudioBackend *backend, const float *interleaved_samples, size_t frame_count)
{
    if (backend == NULL || !backend->is_active || interleaved_samples == NULL || frame_count == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return backend->vtable.submit_pcm_float32(backend->backend_user_data, interleaved_samples, frame_count);
}

size_t audio_backend_queued_frames(const AudioBackend *backend)
{
    if (backend == NULL || !backend->is_active || backend->vtable.get_queued_frames == NULL) {
        return SIZE_ZERO;
    }
    return backend->vtable.get_queued_frames(backend->backend_user_data);
}

EngineResult audio_backend_pause(AudioBackend *backend)
{
    if (backend == NULL || !backend->is_active || backend->vtable.pause == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return backend->vtable.pause(backend->backend_user_data);
}

EngineResult audio_backend_resume(AudioBackend *backend)
{
    if (backend == NULL || !backend->is_active || backend->vtable.resume == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return backend->vtable.resume(backend->backend_user_data);
}
