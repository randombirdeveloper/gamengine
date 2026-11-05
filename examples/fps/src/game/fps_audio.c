#include "game/fps_audio.h"
#include <stddef.h>
#include "core/core_defs.h"
#include "game/fps_audio_defs.h"

EngineResult fps_audio_get_event_asset_path(
    uint32_t audio_event,
    const char **out_path)
{
    if (out_path == NULL || audio_event == FPS_AUDIO_EVENT_NONE || audio_event >= FPS_AUDIO_EVENT_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (audio_event == FPS_AUDIO_EVENT_RIFLE_SHOT) {
        *out_path = FPS_WAV_RIFLE;
    } else if (audio_event == FPS_AUDIO_EVENT_PISTOL_SHOT) {
        *out_path = FPS_WAV_PISTOL;
    } else if (audio_event == FPS_AUDIO_EVENT_SMG_SHOT) {
        *out_path = FPS_WAV_SMG;
    } else if (audio_event == FPS_AUDIO_EVENT_KNIFE_SLASH) {
        *out_path = FPS_WAV_SLASH;
    } else if (audio_event == FPS_AUDIO_EVENT_KNIFE_HIT) {
        *out_path = FPS_WAV_KNIFE_HIT;
    } else if (audio_event == FPS_AUDIO_EVENT_STEP_WALK) {
        *out_path = FPS_WAV_STEP_WALK;
    } else if (audio_event == FPS_AUDIO_EVENT_STEP_SNEAK) {
        *out_path = FPS_WAV_STEP_SNEAK;
    } else if (audio_event == FPS_AUDIO_EVENT_CROUCH) {
        *out_path = FPS_WAV_CROUCH;
    } else if (audio_event == FPS_AUDIO_EVENT_PRONE) {
        *out_path = FPS_WAV_PRONE;
    } else if (audio_event == FPS_AUDIO_EVENT_MONSTER_GROWL) {
        *out_path = FPS_WAV_GROWL;
    } else if (audio_event == FPS_AUDIO_EVENT_MONSTER_ATTACK) {
        *out_path = FPS_WAV_ATTACK;
    } else if (audio_event == FPS_AUDIO_EVENT_MONSTER_HIT) {
        *out_path = FPS_WAV_HURT;
    } else if (audio_event == FPS_AUDIO_EVENT_RELOAD) {
        *out_path = FPS_WAV_RELOAD;
    } else if (audio_event == FPS_AUDIO_EVENT_EQUIP) {
        *out_path = FPS_WAV_EQUIP;
    } else if (audio_event == FPS_AUDIO_EVENT_EXPLOSION) {
        *out_path = FPS_WAV_EXPLOSION;
    } else if (audio_event == FPS_AUDIO_EVENT_FLASHBANG) {
        *out_path = FPS_WAV_FLASHBANG;
    } else if (audio_event == FPS_AUDIO_EVENT_SNIPER_SHOT) {
        *out_path = FPS_WAV_SNIPER_SHOT;
    } else if (audio_event == FPS_AUDIO_EVENT_BOLT) {
        *out_path = FPS_WAV_SNIPER_BOLT;
    } else if (audio_event == FPS_AUDIO_EVENT_SCOPE_IN) {
        *out_path = FPS_WAV_SCOPE_IN;
    } else if (audio_event == FPS_AUDIO_EVENT_SCOPE_OUT) {
        *out_path = FPS_WAV_SCOPE_OUT;
    } else if (audio_event == FPS_AUDIO_EVENT_BREATH_IN) {
        *out_path = FPS_WAV_BREATH_IN;
    } else if (audio_event == FPS_AUDIO_EVENT_BREATH_OUT) {
        *out_path = FPS_WAV_BREATH_OUT;
    } else {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_audio_get_event_volume(
    uint32_t audio_event,
    float *out_volume)
{
    if (out_volume == NULL || audio_event == FPS_AUDIO_EVENT_NONE || audio_event >= FPS_AUDIO_EVENT_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (audio_event == FPS_AUDIO_EVENT_RIFLE_SHOT || audio_event == FPS_AUDIO_EVENT_MONSTER_ATTACK ||
        audio_event == FPS_AUDIO_EVENT_EXPLOSION || audio_event == FPS_AUDIO_EVENT_FLASHBANG ||
        audio_event == FPS_AUDIO_EVENT_SNIPER_SHOT) {
        *out_volume = FPS_VOL_LOUD;
    } else if (audio_event == FPS_AUDIO_EVENT_STEP_SNEAK || audio_event == FPS_AUDIO_EVENT_PRONE) {
        *out_volume = FPS_VOL_SUBTLE;
    } else if (audio_event == FPS_AUDIO_EVENT_CROUCH || audio_event == FPS_AUDIO_EVENT_STEP_WALK ||
               audio_event == FPS_AUDIO_EVENT_SCOPE_IN || audio_event == FPS_AUDIO_EVENT_SCOPE_OUT ||
               audio_event == FPS_AUDIO_EVENT_BREATH_IN || audio_event == FPS_AUDIO_EVENT_BREATH_OUT) {
        *out_volume = FPS_VOL_QUIET;
    } else {
        *out_volume = FPS_VOL_NORMAL;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_audio_is_spatial_event(
    uint32_t audio_event,
    bool *out_is_spatial)
{
    if (out_is_spatial == NULL || audio_event == FPS_AUDIO_EVENT_NONE || audio_event >= FPS_AUDIO_EVENT_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_is_spatial = (audio_event == FPS_AUDIO_EVENT_MONSTER_GROWL ||
                       audio_event == FPS_AUDIO_EVENT_MONSTER_ATTACK ||
                       audio_event == FPS_AUDIO_EVENT_MONSTER_HIT);
    return ENGINE_RESULT_OK;
}
