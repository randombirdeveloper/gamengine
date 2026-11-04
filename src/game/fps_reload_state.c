#include "game/fps_reload_state.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_defs.h"
#include "math/math_defs.h"

EngineResult fps_reload_state_init(FpsReloadState *state, uint32_t weapon_type)
{
    if (state == NULL || weapon_type >= FPS_WEAPON_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsReloadState zero = {0};
    *state = zero;
    state->weapon_type = weapon_type;
    state->has_magazine = (weapon_type != FPS_WEAPON_KNIFE);
    return ENGINE_RESULT_OK;
}

EngineResult fps_reload_state_start(
    FpsReloadState *state,
    uint32_t weapon_type,
    uint32_t current_mag,
    uint32_t mag_capacity,
    uint32_t reserve_ammo,
    uint32_t *out_audio_event)
{
    if (state == NULL || out_audio_event == NULL || weapon_type >= FPS_WEAPON_COUNT ||
        weapon_type != state->weapon_type || mag_capacity == U32_ZERO || current_mag > mag_capacity) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_audio_event = FPS_AUDIO_EVENT_NONE;
    if (state->is_reloading) { return ENGINE_RESULT_OK; }
    if (!state->has_magazine && current_mag != U32_ZERO) { return ENGINE_RESULT_ERR_CORRUPT_STATE; }
    if (weapon_type == FPS_WEAPON_KNIFE || reserve_ammo == U32_ZERO || current_mag >= mag_capacity) {
        return ENGINE_RESULT_OK;
    }
    state->weapon_type = weapon_type;
    state->timer = MATH_ZERO_F32;
    state->is_reloading = true;
    state->mag_in_hand = false;
    state->shells_inserted = U32_ZERO;

    if (weapon_type == FPS_WEAPON_SHOTGUN) {
        state->reload_type = FPS_RELOAD_TYPE_SHOTGUN_TUBE;
        uint32_t needed = mag_capacity - current_mag;
        state->shells_to_insert = (reserve_ammo < needed) ? reserve_ammo : needed;
        state->stage = FPS_RELOAD_STAGE_LOWER;
        state->stage_duration = FPS_RELOAD_LOWER_TIME;
    } else {
        state->reload_type = (current_mag == U32_ZERO || !state->has_magazine) ?
            FPS_RELOAD_TYPE_MAG_EMPTY : FPS_RELOAD_TYPE_MAG_TACTICAL;
        state->stage = FPS_RELOAD_STAGE_LOWER;
        state->stage_duration = FPS_RELOAD_LOWER_TIME;
    }
    *out_audio_event = FPS_AUDIO_EVENT_RELOAD;
    return ENGINE_RESULT_OK;
}

EngineResult fps_reload_state_cancel(FpsReloadState *state)
{
    if (state == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    state->is_reloading = false;
    state->stage = FPS_RELOAD_STAGE_IDLE;
    state->timer = MATH_ZERO_F32;
    state->stage_duration = MATH_ZERO_F32;
    state->mag_in_hand = false;
    return ENGINE_RESULT_OK;
}

static void advance_shotgun_stage(
    FpsReloadState *state,
    uint32_t *inout_current_mag,
    uint32_t *inout_reserve_ammo,
    uint32_t mag_capacity,
    uint32_t *out_audio_event)
{
    if (state->stage == FPS_RELOAD_STAGE_LOWER) {
        state->stage = FPS_RELOAD_STAGE_INSERT;
        state->stage_duration = FPS_RELOAD_SHOTGUN_INSERT_TIME;
    } else if (state->stage == FPS_RELOAD_STAGE_INSERT) {
        if (*inout_reserve_ammo > U32_ZERO && *inout_current_mag < mag_capacity) {
            *inout_reserve_ammo -= U32_ONE;
            *inout_current_mag += U32_ONE;
            state->shells_inserted += U32_ONE;
            *out_audio_event = FPS_AUDIO_EVENT_RELOAD;
        }
        if (state->shells_inserted < state->shells_to_insert &&
            *inout_reserve_ammo > U32_ZERO && *inout_current_mag < mag_capacity) {
            state->stage_duration = FPS_RELOAD_SHOTGUN_INSERT_TIME;
        } else {
            state->stage = FPS_RELOAD_STAGE_READY;
            state->stage_duration = FPS_RELOAD_SHOTGUN_FINISH_TIME;
        }
    } else if (state->stage == FPS_RELOAD_STAGE_READY) {
        state->is_reloading = false;
        state->stage = FPS_RELOAD_STAGE_IDLE;
    }
}

static EngineResult advance_mag_stage(
    FpsReloadState *state,
    uint32_t *inout_current_mag,
    uint32_t *inout_reserve_ammo,
    uint32_t mag_capacity,
    uint32_t *out_audio_event,
    bool *out_spawn_dropped_mag)
{
    if (state->stage == FPS_RELOAD_STAGE_LOWER) {
        state->stage = FPS_RELOAD_STAGE_RELEASE;
        state->stage_duration = FPS_RELOAD_RELEASE_TIME;
    } else if (state->stage == FPS_RELOAD_STAGE_RELEASE) {
        if (*inout_current_mag > UINT32_MAX - *inout_reserve_ammo) { return ENGINE_RESULT_ERR_NUMERIC_OVERFLOW; }
        *out_spawn_dropped_mag = state->has_magazine;
        state->stage = FPS_RELOAD_STAGE_REMOVE;
        state->stage_duration = FPS_RELOAD_REMOVE_TIME;
        state->has_magazine = false;
        state->mag_in_hand = true;
        if (*inout_current_mag > U32_ZERO) {
            *inout_reserve_ammo += *inout_current_mag;
            *inout_current_mag = U32_ZERO;
        }
        *out_audio_event = FPS_AUDIO_EVENT_RELOAD;
    } else if (state->stage == FPS_RELOAD_STAGE_REMOVE) {
        state->stage = FPS_RELOAD_STAGE_INSERT;
        state->stage_duration = FPS_RELOAD_INSERT_TIME;
    } else if (state->stage == FPS_RELOAD_STAGE_INSERT) {
        state->stage = FPS_RELOAD_STAGE_SEAT;
        state->stage_duration = FPS_RELOAD_SEAT_TIME;
    } else if (state->stage == FPS_RELOAD_STAGE_SEAT) {
        state->has_magazine = true;
        state->mag_in_hand = false;
        uint32_t needed = mag_capacity - *inout_current_mag;
        uint32_t to_transfer = (*inout_reserve_ammo < needed) ? *inout_reserve_ammo : needed;
        *inout_current_mag += to_transfer;
        *inout_reserve_ammo -= to_transfer;
        *out_audio_event = FPS_AUDIO_EVENT_EQUIP;
        if (state->reload_type == FPS_RELOAD_TYPE_MAG_EMPTY) {
            state->stage = FPS_RELOAD_STAGE_CHAMBER;
            state->stage_duration = FPS_RELOAD_CHAMBER_TIME;
            *out_audio_event = FPS_AUDIO_EVENT_RELOAD;
        } else {
            state->is_reloading = false;
            state->stage = FPS_RELOAD_STAGE_IDLE;
        }
    } else if (state->stage == FPS_RELOAD_STAGE_CHAMBER) {
        state->is_reloading = false;
        state->stage = FPS_RELOAD_STAGE_IDLE;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_reload_state_step(
    FpsReloadState *state,
    float delta_time,
    uint32_t *inout_current_mag,
    uint32_t *inout_reserve_ammo,
    uint32_t mag_capacity,
    uint32_t *out_audio_event,
    bool *out_spawn_dropped_mag)
{
    if (state == NULL || inout_current_mag == NULL || inout_reserve_ammo == NULL ||
        out_audio_event == NULL || out_spawn_dropped_mag == NULL ||
        !isfinite(delta_time) || delta_time < MATH_ZERO_F32 || mag_capacity == U32_ZERO ||
        *inout_current_mag > mag_capacity) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_audio_event = FPS_AUDIO_EVENT_NONE;
    *out_spawn_dropped_mag = false;
    if (!state->is_reloading) {
        return ENGINE_RESULT_OK;
    }
    if (state->weapon_type >= FPS_WEAPON_COUNT || state->reload_type > FPS_RELOAD_TYPE_SHOTGUN_TUBE ||
        state->stage < FPS_RELOAD_STAGE_LOWER || state->stage > FPS_RELOAD_STAGE_READY ||
        !isfinite(state->stage_duration) || state->stage_duration <= MATH_ZERO_F32 ||
        !isfinite(state->timer) || state->timer < MATH_ZERO_F32 ||
        (!state->has_magazine && *inout_current_mag != U32_ZERO)) { return ENGINE_RESULT_ERR_CORRUPT_STATE; }
    bool tube = state->reload_type == FPS_RELOAD_TYPE_SHOTGUN_TUBE;
    if (tube != (state->weapon_type == FPS_WEAPON_SHOTGUN) || state->weapon_type == FPS_WEAPON_KNIFE ||
        (tube && state->stage != FPS_RELOAD_STAGE_LOWER && state->stage != FPS_RELOAD_STAGE_INSERT && state->stage != FPS_RELOAD_STAGE_READY) ||
        (!tube && state->stage == FPS_RELOAD_STAGE_READY)) { return ENGINE_RESULT_ERR_CORRUPT_STATE; }
    FpsReloadState next = *state;
    uint32_t mag = *inout_current_mag;
    uint32_t reserve = *inout_reserve_ammo;
    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    bool dropped = false;
    next.timer += delta_time;
    if (!isfinite(next.timer)) { return ENGINE_RESULT_ERR_NUMERIC_OVERFLOW; }
    while (next.is_reloading && next.timer >= next.stage_duration) {
        next.timer -= next.stage_duration;
        if (next.reload_type == FPS_RELOAD_TYPE_SHOTGUN_TUBE) {
            advance_shotgun_stage(&next, &mag, &reserve, mag_capacity, &audio);
        } else {
            EngineResult status = advance_mag_stage(&next, &mag, &reserve, mag_capacity, &audio, &dropped);
            if (status != ENGINE_RESULT_OK) { return status; }
        }
    }
    *state = next;
    *inout_current_mag = mag;
    *inout_reserve_ammo = reserve;
    *out_audio_event = audio;
    *out_spawn_dropped_mag = dropped;
    return ENGINE_RESULT_OK;
}
