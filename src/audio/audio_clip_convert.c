#include "audio/audio_clip_convert.h"
#include <math.h>
#include "audio/audio_clip_convert_defs.h"
#include "core/core_defs.h"

static EngineResult measure_clip(const AudioClipSource *source, uint32_t target_rate_hz, size_t *out_count)
{
    if (source == NULL || source->samples == NULL || source->channels == U32_ZERO ||
        source->channels > AUDIO_CLIP_MAX_CHANNELS || source->sample_count == SIZE_ZERO ||
        source->sample_count % source->channels != SIZE_ZERO || source->sample_rate_hz == U32_ZERO ||
        source->sample_rate_hz > AUDIO_CLIP_MAX_RATE_HZ || target_rate_hz == U32_ZERO || target_rate_hz > AUDIO_CLIP_MAX_RATE_HZ) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t frames = source->sample_count / source->channels;
    size_t scaled = SIZE_ZERO;
    EngineResult status = memory_multiply_size_checked(frames, target_rate_hz, &scaled);
    if (status == ENGINE_RESULT_OK) {
        status = memory_add_size_checked(scaled, (size_t)source->sample_rate_hz - SIZE_ONE, &scaled);
    }
    if (status != ENGINE_RESULT_OK) { return status; }
    *out_count = scaled / source->sample_rate_hz;
    for (size_t index = INDEX_FIRST; index < source->sample_count; index += INDEX_STEP) {
        if (!isfinite(source->samples[index])) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    }
    return ENGINE_RESULT_OK;
}

static float read_mono(const AudioClipSource *source, size_t frame)
{
    double value = DOUBLE_ZERO;
    for (uint32_t channel = U32_ZERO; channel < source->channels; channel += U32_ONE) {
        value += (double)source->samples[frame * source->channels + channel];
    }
    return (float)(value / (double)source->channels);
}

EngineResult audio_clip_convert_create(Allocator *allocator, const AudioClipSource *source,
    uint32_t target_rate_hz, AudioMonoClip *out_clip)
{
    if (allocator == NULL || out_clip == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_clip = (AudioMonoClip)CORE_ZERO_INIT;
    size_t count = SIZE_ZERO;
    EngineResult status = measure_clip(source, target_rate_hz, &count);
    if (status != ENGINE_RESULT_OK) { return status; }
    size_t bytes = SIZE_ZERO;
    status = memory_multiply_size_checked(count, sizeof(float), &bytes);
    if (status != ENGINE_RESULT_OK) { return status; }
    float *samples = NULL;
    status = allocator_alloc(allocator, bytes, _Alignof(float), (void **)&samples);
    if (status != ENGINE_RESULT_OK) { return status; }
    size_t frame_count = source->sample_count / source->channels;
    for (size_t index = INDEX_FIRST; index < count; index += INDEX_STEP) {
        double position = (double)index * (double)source->sample_rate_hz / (double)target_rate_hz;
        size_t first = (size_t)position;
        if (first >= frame_count) { first = frame_count - SIZE_ONE; }
        size_t second = first < frame_count - SIZE_ONE ? first + SIZE_ONE : first;
        float blend = (float)(position - (double)first);
        samples[index] = read_mono(source, first) + (read_mono(source, second) - read_mono(source, first)) * blend;
    }
    *out_clip = (AudioMonoClip){samples, count, target_rate_hz};
    return ENGINE_RESULT_OK;
}

void audio_clip_convert_destroy(Allocator *allocator, AudioMonoClip *clip)
{
    if (allocator == NULL || clip == NULL) { return; }
    if (clip->samples != NULL) {
        engine_result_ignore(allocator_free(allocator, clip->samples, clip->sample_count * sizeof(float)));
    }
    *clip = (AudioMonoClip)CORE_ZERO_INIT;
}
