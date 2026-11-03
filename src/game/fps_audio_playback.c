#include "game/fps_audio_playback.h"
#include <string.h>
#include "core/core_defs.h"
#include "game/fps_audio_defs.h"
#include "game/fps_game_module_types.h"

static EngineResult load_clip(FpsGameModule *module, const char *path, AssetAudioWav **out_clip)
{
    uint8_t *bytes = NULL;
    size_t count = SIZE_ZERO;
    EngineResult status = vfs_context_read_entire_file(module->vfs, string_view_from_cstr(path), module->allocator, &bytes, &count);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    status = loader_audio_wav_load(module->allocator, bytes, count, (void **)out_clip);
    EngineResult free_status = allocator_free(module->allocator, bytes, count);
    return status == ENGINE_RESULT_OK ? free_status : status;
}

EngineResult fps_audio_playback_load(FpsGameModule *module)
{
    if (module == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (module->audio_engine == NULL || module->vfs == NULL) {
        return ENGINE_RESULT_OK;
    }
    for (uint32_t event = U32_ONE; event < FPS_AUDIO_EVENT_COUNT; event += U32_ONE) {
        const char *path = NULL;
        EngineResult status = fps_audio_get_event_asset_path(event, &path);
        if (status == ENGINE_RESULT_OK) {
            status = load_clip(module, path, &module->wav_assets[event]);
        }
        if (status != ENGINE_RESULT_OK) {
            fps_audio_playback_shutdown(module);
            return status;
        }
    }
    EngineResult status = load_clip(module, FPS_WAV_AMBIENCE, &module->ambience_wav);
    if (status == ENGINE_RESULT_OK) {
        AssetAudioWav *clip = module->ambience_wav;
        status = audio_engine_play_2d(module->audio_engine, clip->samples_interleaved_f32,
            clip->total_samples, AUDIO_BUS_SFX, FPS_VOL_QUIET, AUDIO_PAN_CENTER, true, &module->ambience_voice);
    }
    if (status != ENGINE_RESULT_OK) {
        fps_audio_playback_shutdown(module);
    }
    return status;
}

EngineResult fps_game_module_play_audio(FpsGameModule *module, uint32_t event)
{
    if (module == NULL || event >= FPS_AUDIO_EVENT_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (event == FPS_AUDIO_EVENT_NONE || module->audio_engine == NULL) {
        return ENGINE_RESULT_OK;
    }
    AssetAudioWav *clip = module->wav_assets[event];
    if (clip == NULL) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    float volume = FLOAT_ZERO;
    EngineResult status = fps_audio_get_event_volume(event, &volume);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    Handle *voice = &module->oneshot_voices[module->voice_cursor];
    audio_engine_stop(module->audio_engine, *voice);
    status = audio_engine_play_2d(module->audio_engine, clip->samples_interleaved_f32,
        clip->total_samples, AUDIO_BUS_SFX, volume, AUDIO_PAN_CENTER, false, voice);
    if (status == ENGINE_RESULT_OK) {
        module->voice_cursor = (module->voice_cursor + SIZE_ONE) % (AUDIO_MAX_VOICES - SIZE_ONE);
    }
    return status;
}

void fps_audio_playback_queue(FpsGameModule *module, uint32_t event)
{
    if (module == NULL) {
        return;
    }
    EngineResult status = fps_game_module_play_audio(module, event);
    if (module->pending_error == ENGINE_RESULT_OK) {
        module->pending_error = status;
    }
}

void fps_audio_playback_shutdown(FpsGameModule *module)
{
    if (module == NULL) {
        return;
    }
    if (module->audio_engine != NULL) {
        audio_engine_stop(module->audio_engine, module->ambience_voice);
        for (size_t index = INDEX_FIRST; index < AUDIO_MAX_VOICES; index += INDEX_STEP) {
            audio_engine_stop(module->audio_engine, module->oneshot_voices[index]);
        }
    }
    memset(module->oneshot_voices, BYTE_ZERO, sizeof(module->oneshot_voices));
    module->ambience_voice = (Handle)CORE_ZERO_INIT;
    module->voice_cursor = SIZE_ZERO;
    for (uint32_t event = U32_ZERO; event < FPS_AUDIO_EVENT_COUNT; event += U32_ONE) {
        if (module->wav_assets[event] != NULL) {
            engine_result_ignore(loader_audio_wav_unload(module->allocator, module->wav_assets[event]));
            module->wav_assets[event] = NULL;
        }
    }
    if (module->ambience_wav != NULL) {
        engine_result_ignore(loader_audio_wav_unload(module->allocator, module->ambience_wav));
        module->ambience_wav = NULL;
    }
}
