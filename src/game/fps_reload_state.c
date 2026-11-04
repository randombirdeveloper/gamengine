#include "game/fps_reload_state.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_defs.h"
#include "math/math_defs.h"

EngineResult fps_reload_state_init(FpsReloadState *state, uint32_t weapon_type, const FpsReloadTimeline *timeline)
{
    if (state == NULL || weapon_type >= FPS_WEAPON_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (weapon_type != FPS_WEAPON_KNIFE) {
        EngineResult status = fps_reload_timeline_validate(timeline, weapon_type == FPS_WEAPON_SHOTGUN);
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    FpsReloadState zero = {0};
    *state = zero;
    if (timeline != NULL) { state->timeline = *timeline; }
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
    EngineResult validation = fps_reload_timeline_validate(&state->timeline, weapon_type == FPS_WEAPON_SHOTGUN);
    if (validation != ENGINE_RESULT_OK) { return validation; }
    state->weapon_type = weapon_type;
    state->timer = MATH_ZERO_F32;
    state->elapsed = MATH_ZERO_F32;
    state->is_reloading = true;
    state->mag_in_hand = false;
    state->shells_inserted = U32_ZERO;

    if (weapon_type == FPS_WEAPON_SHOTGUN) {
        state->reload_type = FPS_RELOAD_TYPE_SHOTGUN_TUBE;
        uint32_t needed = mag_capacity - current_mag;
        state->shells_to_insert = (reserve_ammo < needed) ? reserve_ammo : needed;
        state->stage = FPS_RELOAD_STAGE_LOWER;
        state->stage_duration = state->timeline.stages[FPS_RELOAD_STAGE_LOWER];
    } else {
        state->reload_type = (current_mag == U32_ZERO || !state->has_magazine) ?
            FPS_RELOAD_TYPE_MAG_EMPTY : FPS_RELOAD_TYPE_MAG_TACTICAL;
        state->stage = FPS_RELOAD_STAGE_LOWER;
        state->stage_duration = state->timeline.stages[FPS_RELOAD_STAGE_LOWER];
    }
    state->reload_instance += U32_ONE;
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
    FpsReloadEvent *out_ev)
{
    FpsReloadEvent ev = {0};
    if (state->stage == FPS_RELOAD_STAGE_LOWER) {
        state->stage = FPS_RELOAD_STAGE_INSERT;
        state->stage_duration = state->timeline.stages[FPS_RELOAD_STAGE_INSERT];
        ev.stage = FPS_RELOAD_STAGE_LOWER;
        ev.marker_id = FPS_RELOAD_MARKER_LOWER;
        ev.has_magazine = true;
        ev.mag_in_hand = false;
    } else if (state->stage == FPS_RELOAD_STAGE_INSERT) {
        if (*inout_reserve_ammo > U32_ZERO && *inout_current_mag < mag_capacity) {
            *inout_reserve_ammo -= U32_ONE;
            *inout_current_mag += U32_ONE;
            state->shells_inserted += U32_ONE;
            ev.audio_event = FPS_AUDIO_EVENT_RELOAD;
            ev.marker_id = FPS_RELOAD_MARKER_INSERT_SHELL;
        } else {
            ev.marker_id = FPS_RELOAD_MARKER_INSERT;
        }
        ev.stage = FPS_RELOAD_STAGE_INSERT;
        ev.has_magazine = true;
        ev.mag_in_hand = false;
        if (state->shells_inserted < state->shells_to_insert &&
            *inout_reserve_ammo > U32_ZERO && *inout_current_mag < mag_capacity) {
            state->stage_duration = state->timeline.stages[FPS_RELOAD_STAGE_INSERT];
        } else {
            state->stage = FPS_RELOAD_STAGE_READY;
            state->stage_duration = state->timeline.stages[FPS_RELOAD_STAGE_READY];
        }
    } else if (state->stage == FPS_RELOAD_STAGE_READY) {
        state->is_reloading = false;
        state->stage = FPS_RELOAD_STAGE_IDLE;
        ev.stage = FPS_RELOAD_STAGE_READY;
        ev.marker_id = FPS_RELOAD_MARKER_READY;
        ev.has_magazine = true;
        ev.mag_in_hand = false;
    }
    *out_ev = ev;
}

static EngineResult advance_mag_stage(
    FpsReloadState *state,
    uint32_t *inout_current_mag,
    uint32_t *inout_reserve_ammo,
    uint32_t mag_capacity,
    FpsReloadEvent *out_ev)
{
    FpsReloadEvent ev = {0};
    if (state->stage == FPS_RELOAD_STAGE_LOWER) {
        state->stage = FPS_RELOAD_STAGE_RELEASE;
        state->stage_duration = state->timeline.stages[FPS_RELOAD_STAGE_RELEASE];
        ev.stage = FPS_RELOAD_STAGE_LOWER;
        ev.marker_id = FPS_RELOAD_MARKER_LOWER;
        ev.has_magazine = state->has_magazine;
        ev.mag_in_hand = false;
    } else if (state->stage == FPS_RELOAD_STAGE_RELEASE) {
        if (*inout_current_mag > UINT32_MAX - *inout_reserve_ammo) { return ENGINE_RESULT_ERR_NUMERIC_OVERFLOW; }
        ev.spawn_dropped_mag = state->has_magazine;
        state->stage = FPS_RELOAD_STAGE_REMOVE;
        state->stage_duration = state->timeline.stages[FPS_RELOAD_STAGE_REMOVE];
        state->has_magazine = false;
        state->mag_in_hand = true;
        if (*inout_current_mag > U32_ZERO) {
            *inout_reserve_ammo += *inout_current_mag;
            *inout_current_mag = U32_ZERO;
        }
        ev.stage = FPS_RELOAD_STAGE_RELEASE;
        ev.marker_id = FPS_RELOAD_MARKER_RELEASE;
        ev.audio_event = FPS_AUDIO_EVENT_RELOAD;
        ev.has_magazine = false;
        ev.mag_in_hand = true;
    } else if (state->stage == FPS_RELOAD_STAGE_REMOVE) {
        state->stage = FPS_RELOAD_STAGE_INSERT;
        state->stage_duration = state->timeline.stages[FPS_RELOAD_STAGE_INSERT];
        ev.stage = FPS_RELOAD_STAGE_REMOVE;
        ev.marker_id = FPS_RELOAD_MARKER_REMOVE;
        ev.has_magazine = false;
        ev.mag_in_hand = true;
    } else if (state->stage == FPS_RELOAD_STAGE_INSERT) {
        state->stage = FPS_RELOAD_STAGE_SEAT;
        state->stage_duration = state->timeline.stages[FPS_RELOAD_STAGE_SEAT];
        ev.stage = FPS_RELOAD_STAGE_INSERT;
        ev.marker_id = FPS_RELOAD_MARKER_INSERT;
        ev.has_magazine = false;
        ev.mag_in_hand = true;
    } else if (state->stage == FPS_RELOAD_STAGE_SEAT) {
        state->has_magazine = true;
        state->mag_in_hand = false;
        uint32_t needed = mag_capacity - *inout_current_mag;
        uint32_t to_transfer = (*inout_reserve_ammo < needed) ? *inout_reserve_ammo : needed;
        *inout_current_mag += to_transfer;
        *inout_reserve_ammo -= to_transfer;
        ev.stage = FPS_RELOAD_STAGE_SEAT;
        ev.marker_id = FPS_RELOAD_MARKER_SEAT;
        ev.audio_event = FPS_AUDIO_EVENT_EQUIP;
        ev.has_magazine = true;
        ev.mag_in_hand = false;
        if (state->reload_type == FPS_RELOAD_TYPE_MAG_EMPTY) {
            state->stage = FPS_RELOAD_STAGE_CHAMBER;
            state->stage_duration = state->timeline.stages[FPS_RELOAD_STAGE_CHAMBER];
        } else {
            state->stage = FPS_RELOAD_STAGE_READY;
            state->stage_duration = state->timeline.stages[FPS_RELOAD_STAGE_CHAMBER] + state->timeline.stages[FPS_RELOAD_STAGE_READY];
        }
    } else if (state->stage == FPS_RELOAD_STAGE_CHAMBER) {
        state->stage = FPS_RELOAD_STAGE_READY;
        state->stage_duration = state->timeline.stages[FPS_RELOAD_STAGE_READY];
        ev.stage = FPS_RELOAD_STAGE_CHAMBER;
        ev.marker_id = FPS_RELOAD_MARKER_CHAMBER;
        ev.audio_event = FPS_AUDIO_EVENT_RELOAD;
        ev.has_magazine = true;
        ev.mag_in_hand = false;
    } else if (state->stage == FPS_RELOAD_STAGE_READY) {
        state->is_reloading = false;
        state->stage = FPS_RELOAD_STAGE_IDLE;
        ev.stage = FPS_RELOAD_STAGE_READY;
        ev.marker_id = FPS_RELOAD_MARKER_READY;
        ev.has_magazine = true;
        ev.mag_in_hand = false;
    }
    *out_ev = ev;
    return ENGINE_RESULT_OK;
}

EngineResult fps_reload_state_step(
    FpsReloadState *state,
    float delta_time,
    uint32_t *inout_current_mag,
    uint32_t *inout_reserve_ammo,
    uint32_t mag_capacity,
    FpsReloadEventBatch *out_events)
{
    if (state == NULL || inout_current_mag == NULL || inout_reserve_ammo == NULL ||
        out_events == NULL || !isfinite(delta_time) || delta_time < MATH_ZERO_F32 ||
        mag_capacity == U32_ZERO || *inout_current_mag > mag_capacity) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsReloadEventBatch batch = {0};
    batch.weapon_type = state->weapon_type;
    batch.reload_instance = state->reload_instance;
    batch.reload_type = state->reload_type;
    *out_events = batch;
    if (!state->is_reloading) {
        return ENGINE_RESULT_OK;
    }
    if (state->weapon_type >= FPS_WEAPON_COUNT || state->reload_type > FPS_RELOAD_TYPE_SHOTGUN_TUBE ||
        state->stage < FPS_RELOAD_STAGE_LOWER || state->stage > FPS_RELOAD_STAGE_READY ||
        !isfinite(state->stage_duration) || state->stage_duration <= MATH_ZERO_F32 ||
        !isfinite(state->timer) || state->timer < MATH_ZERO_F32 ||
        (!state->has_magazine && *inout_current_mag != U32_ZERO)) { return ENGINE_RESULT_ERR_CORRUPT_STATE; }
    bool tube = state->reload_type == FPS_RELOAD_TYPE_SHOTGUN_TUBE;
    EngineResult validation = fps_reload_timeline_validate(&state->timeline, tube);
    if (validation != ENGINE_RESULT_OK) { return validation; }
    if (tube != (state->weapon_type == FPS_WEAPON_SHOTGUN) || state->weapon_type == FPS_WEAPON_KNIFE ||
        (tube && state->stage != FPS_RELOAD_STAGE_LOWER && state->stage != FPS_RELOAD_STAGE_INSERT && state->stage != FPS_RELOAD_STAGE_READY)) { return ENGINE_RESULT_ERR_CORRUPT_STATE; }
    FpsReloadState next = *state;
    uint32_t mag = *inout_current_mag;
    uint32_t reserve = *inout_reserve_ammo;
    next.timer += delta_time;
    next.elapsed += delta_time;
    if (!isfinite(next.timer)) { return ENGINE_RESULT_ERR_NUMERIC_OVERFLOW; }
    while (next.is_reloading && next.timer >= next.stage_duration) {
        if (batch.count >= FPS_RELOAD_EVENT_BATCH_CAPACITY) {
            return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
        }
        next.timer -= next.stage_duration;
        FpsReloadEvent ev = {0};
        if (next.reload_type == FPS_RELOAD_TYPE_SHOTGUN_TUBE) {
            advance_shotgun_stage(&next, &mag, &reserve, mag_capacity, &ev);
        } else {
            EngineResult status = advance_mag_stage(&next, &mag, &reserve, mag_capacity, &ev);
            if (status != ENGINE_RESULT_OK) { return status; }
        }
        batch.events[batch.count] = ev;
        batch.count += U32_ONE;
    }
    if (!isfinite(next.elapsed)) { return ENGINE_RESULT_ERR_NUMERIC_OVERFLOW; }
    *state = next;
    *inout_current_mag = mag;
    *inout_reserve_ammo = reserve;
    *out_events = batch;
    return ENGINE_RESULT_OK;
}
