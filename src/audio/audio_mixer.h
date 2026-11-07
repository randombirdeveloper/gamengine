#ifndef AUDIO_AUDIO_MIXER_H
#define AUDIO_AUDIO_MIXER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "audio/audio_defs.h"
#include "containers/handle.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"

typedef struct AudioMixer AudioMixer;

ENGINE_NODISCARD EngineResult audio_mixer_create(
    Allocator *allocator,
    AudioMixer **out_mixer);

ENGINE_NODISCARD EngineResult audio_mixer_destroy(
    AudioMixer *mixer);

ENGINE_NODISCARD EngineResult audio_mixer_play(
    AudioMixer *mixer,
    const float *pcm_samples,
    size_t sample_count,
    AudioBusId bus_id,
    float volume,
    float pan,
    bool looping,
    Handle *out_voice);

void audio_mixer_stop(
    AudioMixer *mixer,
    Handle voice);

void audio_mixer_set_voice_volume_pan(
    AudioMixer *mixer,
    Handle voice,
    float volume,
    float pan);

void audio_mixer_set_voice_pitch(
    AudioMixer *mixer,
    Handle voice,
    float pitch);

void audio_mixer_set_voice_occlusion(
    AudioMixer *mixer,
    Handle voice,
    float occlusion);

void audio_mixer_set_bus_volume(
    AudioMixer *mixer,
    AudioBusId bus_id,
    float volume);

void audio_mixer_set_bus_mute(
    AudioMixer *mixer,
    AudioBusId bus_id,
    bool muted);

void audio_mixer_render_frames(
    AudioMixer *mixer,
    float *out_interleaved_samples,
    size_t frame_count);

size_t audio_mixer_active_voice_count(
    const AudioMixer *mixer);

#endif
