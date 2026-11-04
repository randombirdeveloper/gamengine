#ifndef GAME_FPS_RELOAD_STATE_H
#define GAME_FPS_RELOAD_STATE_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_reload_state_defs.h"
#include "game/fps_reload_timeline.h"

typedef struct FpsReloadState {
    uint32_t stage;
    uint32_t reload_type;
    uint32_t weapon_type;
    float timer;
    float stage_duration;
    float elapsed;
    FpsReloadTimeline timeline;
    bool is_reloading;
    bool has_magazine;
    bool mag_in_hand;
    uint32_t pending_mag_ammo;
    uint32_t shells_to_insert;
    uint32_t shells_inserted;
} FpsReloadState;

ENGINE_NODISCARD EngineResult fps_reload_state_init(
    FpsReloadState *state,
    uint32_t weapon_type, const FpsReloadTimeline *timeline);

ENGINE_NODISCARD EngineResult fps_reload_state_start(
    FpsReloadState *state,
    uint32_t weapon_type,
    uint32_t current_mag,
    uint32_t mag_capacity,
    uint32_t reserve_ammo,
    uint32_t *out_audio_event);

ENGINE_NODISCARD EngineResult fps_reload_state_cancel(
    FpsReloadState *state);

ENGINE_NODISCARD EngineResult fps_reload_state_step(
    FpsReloadState *state,
    float delta_time,
    uint32_t *inout_current_mag,
    uint32_t *inout_reserve_ammo,
    uint32_t mag_capacity,
    uint32_t *out_audio_event,
    bool *out_spawn_dropped_mag);

#endif
