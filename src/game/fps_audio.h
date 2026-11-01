#ifndef GAME_FPS_AUDIO_H
#define GAME_FPS_AUDIO_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_defs.h"

ENGINE_NODISCARD EngineResult fps_audio_get_event_asset_path(
    uint32_t audio_event,
    const char **out_path);

ENGINE_NODISCARD EngineResult fps_audio_get_event_volume(
    uint32_t audio_event,
    float *out_volume);

ENGINE_NODISCARD EngineResult fps_audio_is_spatial_event(
    uint32_t audio_event,
    bool *out_is_spatial);

#endif
