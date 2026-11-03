#ifndef AUDIO_AUDIO_ENGINE_H
#define AUDIO_AUDIO_ENGINE_H

#include "audio/audio_backend.h"
#include "audio/audio_defs.h"
#include "audio/audio_mixer.h"
#include "audio/audio_spatial3d.h"
#include "containers/handle.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"

typedef struct AudioEngine AudioEngine;
const AudioSpec *audio_engine_spec(const AudioEngine *engine);

ENGINE_NODISCARD EngineResult audio_engine_create(
    Allocator *allocator,
    const AudioBackendVTable *backend_vtable,
    void *backend_user_data,
    const AudioSpec *spec,
    AudioEngine **out_engine);

ENGINE_NODISCARD EngineResult audio_engine_destroy(
    AudioEngine *engine);

void audio_engine_update(
    AudioEngine *engine);

void audio_engine_set_listener(
    AudioEngine *engine,
    const AudioSpatialListener *listener);

ENGINE_NODISCARD EngineResult audio_engine_play_2d(
    AudioEngine *engine,
    const float *pcm_samples,
    size_t sample_count,
    AudioBusId bus_id,
    float volume,
    float pan,
    bool looping,
    Handle *out_voice);

ENGINE_NODISCARD EngineResult audio_engine_play_spatial(
    AudioEngine *engine,
    const float *pcm_samples,
    size_t sample_count,
    AudioBusId bus_id,
    const AudioSpatialEmitter *emitter,
    float base_volume,
    bool looping,
    Handle *out_voice);

void audio_engine_update_spatial_voice(
    AudioEngine *engine,
    Handle voice,
    const AudioSpatialEmitter *emitter,
    float base_volume);

void audio_engine_stop(
    AudioEngine *engine,
    Handle voice);

void audio_engine_set_bus_volume(
    AudioEngine *engine,
    AudioBusId bus_id,
    float volume);

AudioMixer *audio_engine_mixer(
    AudioEngine *engine);

#endif
