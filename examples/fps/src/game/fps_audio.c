#include "game/fps_audio.h"
#include <stddef.h>
#include "core/core_defs.h"
#include "game/fps_audio_defs.h"

typedef struct FpsAudioEventDesc {
    const char *path;
    float volume;
    bool is_spatial;
} FpsAudioEventDesc;

static const FpsAudioEventDesc k_audio_events[FPS_AUDIO_EVENT_COUNT] = {
    [FPS_AUDIO_EVENT_NONE] = { NULL, FPS_VOL_NORMAL, false },
    [FPS_AUDIO_EVENT_RIFLE_SHOT] = { FPS_WAV_RIFLE, FPS_VOL_LOUD, false },
    [FPS_AUDIO_EVENT_PISTOL_SHOT] = { FPS_WAV_PISTOL, FPS_VOL_NORMAL, false },
    [FPS_AUDIO_EVENT_SMG_SHOT] = { FPS_WAV_SMG, FPS_VOL_NORMAL, false },
    [FPS_AUDIO_EVENT_KNIFE_SLASH] = { FPS_WAV_SLASH, FPS_VOL_NORMAL, false },
    [FPS_AUDIO_EVENT_KNIFE_HIT] = { FPS_WAV_KNIFE_HIT, FPS_VOL_NORMAL, false },
    [FPS_AUDIO_EVENT_STEP_WALK] = { FPS_WAV_STEP_WALK, FPS_VOL_QUIET, false },
    [FPS_AUDIO_EVENT_STEP_SNEAK] = { FPS_WAV_STEP_SNEAK, FPS_VOL_SUBTLE, false },
    [FPS_AUDIO_EVENT_CROUCH] = { FPS_WAV_CROUCH, FPS_VOL_QUIET, false },
    [FPS_AUDIO_EVENT_PRONE] = { FPS_WAV_PRONE, FPS_VOL_SUBTLE, false },
    [FPS_AUDIO_EVENT_MONSTER_GROWL] = { FPS_WAV_GROWL, FPS_VOL_NORMAL, true },
    [FPS_AUDIO_EVENT_MONSTER_ATTACK] = { FPS_WAV_ATTACK, FPS_VOL_LOUD, true },
    [FPS_AUDIO_EVENT_MONSTER_HIT] = { FPS_WAV_HURT, FPS_VOL_NORMAL, true },
    [FPS_AUDIO_EVENT_RELOAD] = { FPS_WAV_RELOAD, FPS_VOL_NORMAL, false },
    [FPS_AUDIO_EVENT_EQUIP] = { FPS_WAV_EQUIP, FPS_VOL_NORMAL, false },
    [FPS_AUDIO_EVENT_EXPLOSION] = { FPS_WAV_EXPLOSION, FPS_VOL_LOUD, false },
    [FPS_AUDIO_EVENT_FLASHBANG] = { FPS_WAV_FLASHBANG, FPS_VOL_LOUD, false },
    [FPS_AUDIO_EVENT_SNIPER_SHOT] = { FPS_WAV_SNIPER_SHOT, FPS_VOL_LOUD, false },
    [FPS_AUDIO_EVENT_BOLT] = { FPS_WAV_SNIPER_BOLT, FPS_VOL_NORMAL, false },
    [FPS_AUDIO_EVENT_SCOPE_IN] = { FPS_WAV_SCOPE_IN, FPS_VOL_QUIET, false },
    [FPS_AUDIO_EVENT_SCOPE_OUT] = { FPS_WAV_SCOPE_OUT, FPS_VOL_QUIET, false },
    [FPS_AUDIO_EVENT_BREATH_IN] = { FPS_WAV_BREATH_IN, FPS_VOL_QUIET, false },
    [FPS_AUDIO_EVENT_BREATH_OUT] = { FPS_WAV_BREATH_OUT, FPS_VOL_QUIET, false }
};

EngineResult fps_audio_get_event_asset_path(
    uint32_t audio_event,
    const char **out_path)
{
    if (out_path == NULL || audio_event == FPS_AUDIO_EVENT_NONE || audio_event >= FPS_AUDIO_EVENT_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    const char *p = k_audio_events[audio_event].path;
    if (p == NULL) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    *out_path = p;
    return ENGINE_RESULT_OK;
}

EngineResult fps_audio_get_event_volume(
    uint32_t audio_event,
    float *out_volume)
{
    if (out_volume == NULL || audio_event == FPS_AUDIO_EVENT_NONE || audio_event >= FPS_AUDIO_EVENT_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_volume = k_audio_events[audio_event].volume;
    return ENGINE_RESULT_OK;
}

EngineResult fps_audio_is_spatial_event(
    uint32_t audio_event,
    bool *out_is_spatial)
{
    if (out_is_spatial == NULL || audio_event == FPS_AUDIO_EVENT_NONE || audio_event >= FPS_AUDIO_EVENT_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_is_spatial = k_audio_events[audio_event].is_spatial;
    return ENGINE_RESULT_OK;
}
