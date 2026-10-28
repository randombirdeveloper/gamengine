#include "audio/audio_mixer.h"
#include <string.h>
#include "containers/slot_map.h"
#include "core/core_defs.h"
#include "memory/memory_defs.h"

typedef struct MixerVoice {
    Handle handle;
    AudioBusId bus_id;
    const float *samples;
    size_t sample_count;
    size_t play_head;
    float volume;
    float pan;
    bool looping;
    bool active;
} MixerVoice;

typedef struct MixerBus {
    float volume;
    bool muted;
} MixerBus;

struct AudioMixer {
    Allocator *allocator;
    SlotMap voice_pool;
    MixerBus buses[AUDIO_MAX_BUSES];
};

static void compute_stereo_gains(float volume, float pan, float *out_left, float *out_right)
{
    float clamped_pan = (pan < AUDIO_PAN_LEFT) ? AUDIO_PAN_LEFT : ((pan > AUDIO_PAN_RIGHT) ? AUDIO_PAN_RIGHT : pan);
    *out_left = volume * AUDIO_HALF_GAIN * (AUDIO_CLIP_MAX - clamped_pan);
    *out_right = volume * AUDIO_HALF_GAIN * (AUDIO_CLIP_MAX + clamped_pan);
}

EngineResult audio_mixer_create(Allocator *allocator, AudioMixer **out_mixer)
{
    AudioMixer *mixer = NULL;
    SlotMapConfig sm_cfg = {sizeof(MixerVoice), MEMORY_PTR_ALIGNMENT_BYTES, AUDIO_MAX_VOICES, AUDIO_VOICE_RESOURCE_TYPE_ID};
    EngineResult status = ENGINE_RESULT_OK;

    if (allocator == NULL || out_mixer == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    status = allocator_alloc_zeroed(allocator, sizeof(AudioMixer), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&mixer);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    mixer->allocator = allocator;
    status = slot_map_create(allocator, &sm_cfg, &mixer->voice_pool);
    if (status != ENGINE_RESULT_OK) {
        engine_result_ignore(allocator_free(allocator, mixer, sizeof(AudioMixer)));
        return status;
    }
    for (size_t b = INDEX_FIRST; b < AUDIO_MAX_BUSES; b += INDEX_STEP) {
        mixer->buses[b].volume = AUDIO_VOLUME_MAX;
        mixer->buses[b].muted = false;
    }
    *out_mixer = mixer;
    return ENGINE_RESULT_OK;
}

EngineResult audio_mixer_destroy(AudioMixer *mixer)
{
    Allocator *allocator = NULL;
    if (mixer == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    allocator = mixer->allocator;
    engine_result_ignore(slot_map_destroy(&mixer->voice_pool));
    return allocator_free(allocator, mixer, sizeof(AudioMixer));
}

EngineResult audio_mixer_play(
    AudioMixer *mixer,
    const float *pcm_samples,
    size_t sample_count,
    AudioBusId bus_id,
    float volume,
    float pan,
    bool looping,
    Handle *out_voice)
{
    MixerVoice voice = {0};
    Handle handle = {0};
    void *ptr = NULL;
    EngineResult status = ENGINE_RESULT_OK;

    if (mixer == NULL || pcm_samples == NULL || sample_count == SIZE_ZERO ||
        (size_t)bus_id >= AUDIO_MAX_BUSES || out_voice == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    voice.bus_id = bus_id;
    voice.samples = pcm_samples;
    voice.sample_count = sample_count;
    voice.play_head = SIZE_ZERO;
    voice.volume = (volume < AUDIO_VOLUME_MIN) ? AUDIO_VOLUME_MIN : ((volume > AUDIO_VOLUME_MAX) ? AUDIO_VOLUME_MAX : volume);
    voice.pan = pan;
    voice.looping = looping;
    voice.active = true;

    status = slot_map_insert(&mixer->voice_pool, &voice, &handle);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    if (slot_map_resolve_mutable(&mixer->voice_pool, handle, &ptr) == ENGINE_RESULT_OK && ptr != NULL) {
        ((MixerVoice *)ptr)->handle = handle;
    }
    *out_voice = handle;
    return ENGINE_RESULT_OK;
}

void audio_mixer_stop(AudioMixer *mixer, Handle voice)
{
    if (mixer != NULL && resource_handle_is_valid(voice, AUDIO_VOICE_RESOURCE_TYPE_ID)) {
        engine_result_ignore(slot_map_remove(&mixer->voice_pool, voice, NULL));
    }
}

void audio_mixer_set_voice_volume_pan(AudioMixer *mixer, Handle voice, float volume, float pan)
{
    void *ptr = NULL;
    if (mixer != NULL && resource_handle_is_valid(voice, AUDIO_VOICE_RESOURCE_TYPE_ID)) {
        if (slot_map_resolve_mutable(&mixer->voice_pool, voice, &ptr) == ENGINE_RESULT_OK && ptr != NULL) {
            MixerVoice *v = (MixerVoice *)ptr;
            v->volume = (volume < AUDIO_VOLUME_MIN) ? AUDIO_VOLUME_MIN : ((volume > AUDIO_VOLUME_MAX) ? AUDIO_VOLUME_MAX : volume);
            v->pan = pan;
        }
    }
}

void audio_mixer_set_bus_volume(AudioMixer *mixer, AudioBusId bus_id, float volume)
{
    if (mixer != NULL && (size_t)bus_id < AUDIO_MAX_BUSES) {
        mixer->buses[bus_id].volume = (volume < AUDIO_VOLUME_MIN) ? AUDIO_VOLUME_MIN : ((volume > AUDIO_VOLUME_MAX) ? AUDIO_VOLUME_MAX : volume);
    }
}

void audio_mixer_set_bus_mute(AudioMixer *mixer, AudioBusId bus_id, bool muted)
{
    if (mixer != NULL && (size_t)bus_id < AUDIO_MAX_BUSES) {
        mixer->buses[bus_id].muted = muted;
    }
}

void audio_mixer_render_frames(AudioMixer *mixer, float *out_interleaved, size_t frame_count)
{
    Handle dead_voices[AUDIO_MAX_VOICES] = {0};
    size_t dead_count = SIZE_ZERO;

    if (mixer == NULL || out_interleaved == NULL || frame_count == SIZE_ZERO) {
        return;
    }
    memset(out_interleaved, (int)BYTE_ZERO, frame_count * AUDIO_CHANNELS_DEFAULT * sizeof(float));

    if (mixer->buses[AUDIO_BUS_MASTER].muted) {
        return;
    }
    float master_vol = mixer->buses[AUDIO_BUS_MASTER].volume;
    size_t active_count = slot_map_active_count(&mixer->voice_pool);
    MixerVoice *voices = (MixerVoice *)slot_map_dense_data_mutable(&mixer->voice_pool);

    for (size_t idx = INDEX_FIRST; idx < active_count; idx += INDEX_STEP) {
        MixerVoice *v = &voices[idx];
        if (!v->active || mixer->buses[v->bus_id].muted) {
            continue;
        }
        float bus_vol = mixer->buses[v->bus_id].volume * master_vol;
        float gain_l = FLOAT_ZERO;
        float gain_r = FLOAT_ZERO;
        compute_stereo_gains(v->volume * bus_vol, v->pan, &gain_l, &gain_r);

        for (size_t f = INDEX_FIRST; f < frame_count; f += INDEX_STEP) {
            if (v->play_head >= v->sample_count) {
                if (v->looping) {
                    v->play_head = SIZE_ZERO;
                } else {
                    v->active = false;
                    dead_voices[dead_count++] = v->handle;
                    break;
                }
            }
            float sample = v->samples[v->play_head++];
            out_interleaved[f * (size_t)AUDIO_CHANNELS_DEFAULT] += sample * gain_l;
            out_interleaved[f * (size_t)AUDIO_CHANNELS_DEFAULT + SIZE_ONE] += sample * gain_r;
        }
    }
    for (size_t d = INDEX_FIRST; d < dead_count; d += INDEX_STEP) {
        engine_result_ignore(slot_map_remove(&mixer->voice_pool, dead_voices[d], NULL));
    }
    for (size_t s = INDEX_FIRST; s < frame_count * AUDIO_CHANNELS_DEFAULT; s += INDEX_STEP) {
        if (out_interleaved[s] > AUDIO_CLIP_MAX) { out_interleaved[s] = AUDIO_CLIP_MAX; }
        if (out_interleaved[s] < AUDIO_CLIP_MIN) { out_interleaved[s] = AUDIO_CLIP_MIN; }
    }
}

size_t audio_mixer_active_voice_count(const AudioMixer *mixer)
{
    return (mixer != NULL) ? slot_map_active_count(&mixer->voice_pool) : SIZE_ZERO;
}
