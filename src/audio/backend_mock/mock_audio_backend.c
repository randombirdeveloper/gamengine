#include "audio/backend_mock/mock_audio_backend.h"
#include <string.h>
#include "audio/audio_defs.h"
#include "core/core_defs.h"
#include "memory/memory_defs.h"

struct MockAudioBackend {
    Allocator *allocator;
    float sample_buffer[AUDIO_MOCK_BUFFER_CAP_FRAMES * AUDIO_CHANNELS_DEFAULT];
    size_t sample_count;
    size_t submitted_frames;
    AudioSpec spec;
    bool active;
    bool paused;
};

static EngineResult mock_audio_init(void *user_data, const AudioSpec *spec)
{
    MockAudioBackend *b = (MockAudioBackend *)user_data;
    if (b == NULL || spec == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    b->spec = *spec;
    b->active = true;
    b->paused = false;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_audio_shutdown(void *user_data)
{
    MockAudioBackend *b = (MockAudioBackend *)user_data;
    if (b == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    b->active = false;
    b->paused = false;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_audio_submit(void *user_data, const float *samples, size_t frame_count)
{
    MockAudioBackend *b = (MockAudioBackend *)user_data;
    size_t total_samples = SIZE_ZERO;

    if (b == NULL || samples == NULL || frame_count == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    total_samples = frame_count * (size_t)b->spec.channels;
    if ((b->sample_count + total_samples) > sizeof(b->sample_buffer) / sizeof(b->sample_buffer[INDEX_FIRST])) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    memcpy(b->sample_buffer + b->sample_count, samples, total_samples * sizeof(float));
    b->sample_count += total_samples;
    b->submitted_frames += frame_count;
    return ENGINE_RESULT_OK;
}

static size_t mock_audio_queued(void *user_data)
{
    MockAudioBackend *b = (MockAudioBackend *)user_data;
    return (b != NULL) ? b->submitted_frames : SIZE_ZERO;
}

static EngineResult mock_audio_pause(void *user_data)
{
    MockAudioBackend *b = (MockAudioBackend *)user_data;
    if (b == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    b->paused = true;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_audio_resume(void *user_data)
{
    MockAudioBackend *b = (MockAudioBackend *)user_data;
    if (b == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    b->paused = false;
    return ENGINE_RESULT_OK;
}

AudioBackendVTable mock_audio_backend_vtable(void)
{
    AudioBackendVTable vt = {0};
    vt.init = mock_audio_init;
    vt.shutdown = mock_audio_shutdown;
    vt.submit_pcm_float32 = mock_audio_submit;
    vt.get_queued_frames = mock_audio_queued;
    vt.pause = mock_audio_pause;
    vt.resume = mock_audio_resume;
    return vt;
}

EngineResult mock_audio_backend_create(Allocator *allocator, MockAudioBackend **out_backend)
{
    MockAudioBackend *b = NULL;
    EngineResult status = ENGINE_RESULT_OK;

    if (allocator == NULL || out_backend == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    status = allocator_alloc_zeroed(allocator, sizeof(MockAudioBackend), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&b);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    b->allocator = allocator;
    *out_backend = b;
    return ENGINE_RESULT_OK;
}

EngineResult mock_audio_backend_destroy(MockAudioBackend *backend)
{
    if (backend == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return allocator_free(backend->allocator, backend, sizeof(MockAudioBackend));
}

size_t mock_audio_backend_submitted_frame_count(const MockAudioBackend *backend)
{
    return (backend != NULL) ? backend->submitted_frames : SIZE_ZERO;
}

float mock_audio_backend_get_sample(const MockAudioBackend *backend, size_t sample_index)
{
    return (backend != NULL && sample_index < backend->sample_count) ? backend->sample_buffer[sample_index] : FLOAT_ZERO;
}

void mock_audio_backend_clear(MockAudioBackend *backend)
{
    if (backend != NULL) {
        backend->sample_count = SIZE_ZERO;
        backend->submitted_frames = SIZE_ZERO;
    }
}

bool mock_audio_backend_is_paused(const MockAudioBackend *backend)
{
    return (backend != NULL) ? backend->paused : false;
}
