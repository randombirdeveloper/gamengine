#include "game/fps_audio_playback.h"
#include <string.h>
#include "assets/asset_registry.h"
#include "config/config_parser.h"
#include "config/config_schema.h"
#include "core/core_defs.h"
#include "game/fps_audio.h"
#include "game/fps_audio_defs.h"
#include "game/fps_game_module_types.h"

static EngineResult load_clip(FpsGameModule *module, AssetRegistry *registry, const char *key, AudioMonoClip *out_clip)
{
    AssetHandle handle = ASSET_HANDLE_INVALID;
    EngineResult status = asset_registry_acquire_by_name(registry, string_view_from_cstr(key), &handle);
    if (status != ENGINE_RESULT_OK) { return status; }
    void *data = NULL;
    status = asset_registry_get_data(registry, handle, &data);
    if (status == ENGINE_RESULT_OK && data != NULL) {
        const AssetAudioWav *decoded = data;
        AudioClipSource source = {decoded->samples_interleaved_f32, decoded->total_samples,
            decoded->channel_count, decoded->sample_rate};
        status = audio_clip_convert_create(module->allocator, &source, audio_engine_spec(module->audio_engine)->sample_rate, out_clip);
    } else if (status == ENGINE_RESULT_OK) {
        status = ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }
    EngineResult released = asset_registry_release(registry, handle);
    return status == ENGINE_RESULT_OK ? released : status;
}

static EngineResult load_profiles(FpsGameModule *module, AssetRegistry *registry)
{
    ConfigStore *store = NULL;
    EngineResult status = config_store_create(module->allocator, &store);
    if (status != ENGINE_RESULT_OK) { return status; }
    status = config_parser_load_vfs(store, module->vfs, string_view_from_cstr(FPS_AUDIO_MANIFEST_URI), module->allocator);
    static const char *const keys[] = FPS_AUDIO_ASSET_KEYS;
    static const char *const gains[] = FPS_AUDIO_GAIN_KEYS;
    for (uint32_t event = U32_ZERO; status == ENGINE_RESULT_OK && event < FPS_AUDIO_EVENT_COUNT; event += U32_ONE) {
        ConfigFieldSchema schema = {gains[event], CONFIG_VALUE_TYPE_FLOAT64, true, AUDIO_VOLUME_MIN, AUDIO_VOLUME_MAX};
        status = config_schema_validate_section(store, &schema, SIZE_ONE);
        double gain = DOUBLE_ZERO;
        if (status == ENGINE_RESULT_OK) { status = config_store_get_float64(store, string_view_from_cstr(gains[event]), &gain); }
        if (status == ENGINE_RESULT_OK) {
            module->audio_gains[event] = (float)gain;
            status = load_clip(module, registry, keys[event], &module->audio_clips[event]);
        }
    }
    engine_result_ignore(config_store_destroy(store));
    return status;
}

EngineResult fps_audio_playback_load(FpsGameModule *module)
{
    if (module == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (module->audio_engine == NULL || module->vfs == NULL) { return ENGINE_RESULT_OK; }
    AssetManifest manifest = {0};
    AssetRegistry registry = {0};
    EngineResult status = asset_manifest_create(module->allocator, FPS_AUDIO_EVENT_COUNT, &manifest);
    if (status == ENGINE_RESULT_OK) {
        status = asset_manifest_load_vfs(module->allocator, module->vfs, string_view_from_cstr(FPS_AUDIO_MANIFEST_URI), &manifest);
    }
    if (status == ENGINE_RESULT_OK) {
        status = asset_registry_create(module->allocator, module->vfs, &manifest, FPS_AUDIO_EVENT_COUNT, &registry);
    }
    AssetLoaderVTable loader = {0};
    if (status == ENGINE_RESULT_OK) { status = loader_audio_wav_create_vtable(&loader); }
    if (status == ENGINE_RESULT_OK) { status = asset_registry_register_loader(&registry, &loader); }
    if (status == ENGINE_RESULT_OK) { status = load_profiles(module, &registry); }
    if (registry.allocator != NULL) { engine_result_ignore(asset_registry_destroy(&registry)); }
    if (manifest.allocator != NULL) { engine_result_ignore(asset_manifest_destroy(&manifest)); }
    if (status == ENGINE_RESULT_OK) {
        AudioMonoClip *clip = &module->audio_clips[FPS_AUDIO_EVENT_NONE];
        status = audio_engine_play_2d(module->audio_engine, clip->samples, clip->sample_count,
            AUDIO_BUS_MUSIC, module->audio_gains[FPS_AUDIO_EVENT_NONE], AUDIO_PAN_CENTER, true, &module->ambience_voice);
    }
    if (status != ENGINE_RESULT_OK) { fps_audio_playback_shutdown(module); }
    return status;
}

EngineResult fps_game_module_play_audio_at(FpsGameModule *module, uint32_t event, Vec3 position)
{
    if (module == NULL || event >= FPS_AUDIO_EVENT_COUNT) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (event == FPS_AUDIO_EVENT_NONE || module->audio_engine == NULL) { return ENGINE_RESULT_OK; }
    const char *asset_path = NULL;
    if (fps_audio_get_event_asset_path(event, &asset_path) != ENGINE_RESULT_OK) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    AudioMonoClip *clip = &module->audio_clips[event];
    if (clip->samples == NULL) { return ENGINE_RESULT_ERR_NOT_FOUND; }
    float gain = module->audio_gains[event];
    if (gain <= AUDIO_VOLUME_MIN) {
        engine_result_ignore(fps_audio_get_event_volume(event, &gain));
    }
    bool is_spatial = false;
    engine_result_ignore(fps_audio_is_spatial_event(event, &is_spatial));
    Handle *voice = &module->oneshot_voices[module->voice_cursor];
    audio_engine_stop(module->audio_engine, *voice);
    EngineResult status = ENGINE_RESULT_OK;
    if (is_spatial) {
        AudioSpatialEmitter emitter = audio_spatial_emitter_default();
        emitter.pos_x = position.x;
        emitter.pos_y = position.y;
        emitter.pos_z = position.z;
        status = audio_engine_play_spatial(module->audio_engine, clip->samples, clip->sample_count,
            AUDIO_BUS_SFX, &emitter, gain, false, voice);
    } else {
        status = audio_engine_play_2d(module->audio_engine, clip->samples, clip->sample_count,
            AUDIO_BUS_SFX, gain, AUDIO_PAN_CENTER, false, voice);
    }
    if (status == ENGINE_RESULT_OK) {
        module->voice_cursor = (module->voice_cursor + SIZE_ONE) % (AUDIO_MAX_VOICES - SIZE_ONE);
    }
    return status;
}

EngineResult fps_game_module_play_audio(FpsGameModule *module, uint32_t event)
{
    Vec3 pos = (module != NULL && module->game != NULL) ? module->game->player.position : vec3_zero();
    return fps_game_module_play_audio_at(module, event, pos);
}

void fps_audio_playback_queue(FpsGameModule *module, uint32_t event)
{
    if (module == NULL) { return; }
    EngineResult status = fps_game_module_play_audio(module, event);
    if (module->pending_error == ENGINE_RESULT_OK) { module->pending_error = status; }
}

void fps_audio_playback_shutdown(FpsGameModule *module)
{
    if (module == NULL) { return; }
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
        audio_clip_convert_destroy(module->allocator, &module->audio_clips[event]);
    }
}
