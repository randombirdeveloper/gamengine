#include "audio/audio_engine.h"
#include <string.h>
#include "core/core_defs.h"
#include "memory/memory_defs.h"

struct AudioEngine {
    Allocator *allocator;
    AudioBackend backend;
    AudioMixer *mixer;
    AudioSpatialListener listener;
    float mix_scratch[AUDIO_BUFFER_FRAMES_DEFAULT * AUDIO_CHANNELS_DEFAULT];
};

const AudioSpec *audio_engine_spec(const AudioEngine *engine)
{
    return engine != NULL ? &engine->backend.spec : NULL;
}

EngineResult audio_engine_create(
    Allocator *allocator,
    const AudioBackendVTable *backend_vtable,
    void *backend_user_data,
    const AudioSpec *spec,
    AudioEngine **out_engine)
{
    AudioEngine *eng = NULL;
    EngineResult status = ENGINE_RESULT_OK;

    if (allocator == NULL || backend_vtable == NULL || spec == NULL || out_engine == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    status = allocator_alloc_zeroed(allocator, sizeof(AudioEngine), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&eng);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    eng->allocator = allocator;
    eng->listener = audio_spatial_listener_default();

    status = audio_backend_init(&eng->backend, backend_vtable, backend_user_data, spec);
    if (status == ENGINE_RESULT_OK) {
        status = audio_mixer_create(allocator, &eng->mixer);
    }
    if (status != ENGINE_RESULT_OK) {
        engine_result_ignore(audio_engine_destroy(eng));
        return status;
    }
    *out_engine = eng;
    return ENGINE_RESULT_OK;
}

EngineResult audio_engine_destroy(AudioEngine *engine)
{
    Allocator *allocator = NULL;
    if (engine == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    allocator = engine->allocator;
    if (engine->mixer != NULL) {
        engine_result_ignore(audio_mixer_destroy(engine->mixer));
    }
    engine_result_ignore(audio_backend_shutdown(&engine->backend));
    return allocator_free(allocator, engine, sizeof(AudioEngine));
}

void audio_engine_update(AudioEngine *engine)
{
    if (engine == NULL || engine->mixer == NULL) {
        return;
    }
    if (audio_backend_queued_frames(&engine->backend) >= AUDIO_QUEUED_FRAMES_LIMIT) {
        return;
    }
    size_t frame_count = (size_t)engine->backend.spec.buffer_frames;
    if (frame_count > AUDIO_BUFFER_FRAMES_DEFAULT) {
        frame_count = AUDIO_BUFFER_FRAMES_DEFAULT;
    }
    audio_mixer_render_frames(engine->mixer, engine->mix_scratch, frame_count);
    engine_result_ignore(audio_backend_submit_frames(&engine->backend, engine->mix_scratch, frame_count));
}

void audio_engine_set_listener(AudioEngine *engine, const AudioSpatialListener *listener)
{
    if (engine != NULL && listener != NULL) {
        engine->listener = *listener;
    }
}

EngineResult audio_engine_play_2d(
    AudioEngine *engine,
    const float *pcm_samples,
    size_t sample_count,
    AudioBusId bus_id,
    float volume,
    float pan,
    bool looping,
    Handle *out_voice)
{
    if (engine == NULL || engine->mixer == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return audio_mixer_play(engine->mixer, pcm_samples, sample_count, bus_id, volume, pan, looping, out_voice);
}

EngineResult audio_engine_play_spatial(
    AudioEngine *engine,
    const float *pcm_samples,
    size_t sample_count,
    AudioBusId bus_id,
    const AudioSpatialEmitter *emitter,
    float base_volume,
    bool looping,
    Handle *out_voice)
{
    float attenuation = AUDIO_VOLUME_MIN;
    float pan = AUDIO_PAN_CENTER;

    if (engine == NULL || emitter == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    audio_spatial_calculate(&engine->listener, emitter, &attenuation, &pan);
    return audio_engine_play_2d(
        engine, pcm_samples, sample_count, bus_id, base_volume * attenuation, pan, looping, out_voice);
}

void audio_engine_update_spatial_voice(
    AudioEngine *engine, Handle voice, const AudioSpatialEmitter *emitter, float base_volume)
{
    float attenuation = AUDIO_VOLUME_MIN;
    float pan = AUDIO_PAN_CENTER;

    if (engine == NULL || engine->mixer == NULL || emitter == NULL) {
        return;
    }
    audio_spatial_calculate(&engine->listener, emitter, &attenuation, &pan);
    audio_mixer_set_voice_volume_pan(engine->mixer, voice, base_volume * attenuation, pan);
}

void audio_engine_stop(AudioEngine *engine, Handle voice)
{
    if (engine != NULL && engine->mixer != NULL) {
        audio_mixer_stop(engine->mixer, voice);
    }
}

void audio_engine_set_bus_volume(AudioEngine *engine, AudioBusId bus_id, float volume)
{
    if (engine != NULL && engine->mixer != NULL) {
        audio_mixer_set_bus_volume(engine->mixer, bus_id, volume);
    }
}

AudioMixer *audio_engine_mixer(AudioEngine *engine)
{
    return (engine != NULL) ? engine->mixer : NULL;
}
