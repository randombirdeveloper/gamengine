#include "game/fps_aim.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_defs.h"

EngineResult fps_aim_state_init(FpsAimState *state)
{
    if (state == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    state->phase = FPS_AIM_PHASE_IDLE;
    state->blend = FPS_AIM_BLEND_MIN;
    state->blend_previous = FPS_AIM_BLEND_MIN;
    state->zoom_stage = FPS_AIM_U32_ZERO;
    state->current_stage_blend = FPS_AIM_BLEND_MAX;
    state->toggle_latched = false;
    state->weapon_type_latched = FPS_AIM_U32_ZERO;
    return ENGINE_RESULT_OK;
}

EngineResult fps_aim_state_reset(FpsAimState *state)
{
    if (state == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    state->phase = FPS_AIM_PHASE_IDLE;
    state->blend = FPS_AIM_BLEND_MIN;
    state->blend_previous = FPS_AIM_BLEND_MIN;
    state->zoom_stage = FPS_AIM_U32_ZERO;
    state->current_stage_blend = FPS_AIM_BLEND_MAX;
    state->toggle_latched = false;
    return ENGINE_RESULT_OK;
}

float fps_aim_get_current_magnification(
    const FpsAimState *state,
    const FpsAimWeaponScope *scope)
{
    if (state == NULL || scope == NULL || !scope->enabled || scope->stage_count == FPS_AIM_U32_ZERO) {
        return FPS_AIM_BLEND_MAX;
    }
    uint32_t stage = state->zoom_stage < scope->stage_count ? state->zoom_stage : FPS_AIM_U32_ZERO;
    float target_mag = scope->stages[stage] > FPS_AIM_BLEND_MAX ? scope->stages[stage] : FPS_AIM_BLEND_MAX;
    return FPS_AIM_BLEND_MAX + (target_mag - FPS_AIM_BLEND_MAX) * state->blend;
}

EngineResult fps_aim_update(
    FpsAimState *state,
    const FpsAimInput *input,
    const FpsAimWeaponScope *scope,
    const FpsAimSettings *settings,
    uint32_t current_weapon_type,
    bool force_exit,
    bool deny_enter,
    float delta_time)
{
    if (state == NULL || input == NULL || scope == NULL || settings == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!isfinite(delta_time) || delta_time <= FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (current_weapon_type != state->weapon_type_latched) {
        state->weapon_type_latched = current_weapon_type;
        state->toggle_latched = false;
        state->blend = FPS_AIM_BLEND_MIN;
        state->blend_previous = FPS_AIM_BLEND_MIN;
        state->phase = FPS_AIM_PHASE_IDLE;
        state->zoom_stage = FPS_AIM_U32_ZERO;
        state->current_stage_blend = FPS_AIM_BLEND_MAX;
        return ENGINE_RESULT_OK;
    }
    if (!scope->enabled) {
        state->blend_previous = state->blend;
        state->blend = FPS_AIM_BLEND_MIN;
        state->phase = FPS_AIM_PHASE_IDLE;
        state->toggle_latched = false;
        return ENGINE_RESULT_OK;
    }
    if (force_exit) {
        state->toggle_latched = false;
    }
    bool want_aim = false;
    if (settings->mode == FPS_AIM_MODE_TOGGLE) {
        if (input->aim_pressed && !deny_enter && !force_exit) {
            state->toggle_latched = !state->toggle_latched;
        }
        if (force_exit) {
            state->toggle_latched = false;
        }
        want_aim = state->toggle_latched;
    } else {
        want_aim = input->aim_held && !deny_enter && !force_exit;
    }
    state->blend_previous = state->blend;
    float blend_dur = scope->blend_seconds > FPS_AIM_EPSILON_TIME ? scope->blend_seconds : FPS_AIM_DEFAULT_BLEND_SECONDS;
    float step = delta_time / blend_dur;
    if (want_aim) {
        if (state->blend < FPS_AIM_BLEND_MAX) {
            state->blend += step;
            if (state->blend >= FPS_AIM_BLEND_MAX) {
                state->blend = FPS_AIM_BLEND_MAX;
                state->phase = FPS_AIM_PHASE_AIMED;
            } else {
                state->phase = FPS_AIM_PHASE_ENTERING;
            }
        } else {
            state->blend = FPS_AIM_BLEND_MAX;
            state->phase = FPS_AIM_PHASE_AIMED;
        }
    } else {
        if (state->blend > FPS_AIM_BLEND_MIN) {
            state->blend -= step;
            if (state->blend <= FPS_AIM_BLEND_MIN) {
                state->blend = FPS_AIM_BLEND_MIN;
                state->phase = FPS_AIM_PHASE_IDLE;
            } else {
                state->phase = FPS_AIM_PHASE_EXITING;
            }
        } else {
            state->blend = FPS_AIM_BLEND_MIN;
            state->phase = FPS_AIM_PHASE_IDLE;
        }
    }
    if (scope->stage_count > FPS_AIM_U32_ONE) {
        if (input->zoom_cycle) {
            state->zoom_stage = (state->zoom_stage + FPS_AIM_U32_ONE) % scope->stage_count;
        } else if (input->zoom_step != FPS_AIM_I32_ZERO) {
            int32_t next = (int32_t)state->zoom_stage + input->zoom_step;
            if (next < FPS_AIM_I32_ZERO) {
                next = FPS_AIM_I32_ZERO;
            }
            if (next >= (int32_t)scope->stage_count) {
                next = (int32_t)scope->stage_count - (int32_t)FPS_AIM_U32_ONE;
            }
            state->zoom_stage = (uint32_t)next;
        }
    } else {
        state->zoom_stage = FPS_AIM_U32_ZERO;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_aim_get_default_weapon_scope(
    uint32_t weapon_type,
    FpsAimWeaponScope *out_scope)
{
    if (out_scope == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_scope = (FpsAimWeaponScope)CORE_ZERO_INIT;
    out_scope->exit_on_reload = true;
    out_scope->scope_sensitivity = FPS_AIM_DEFAULT_SENSITIVITY_SCALE;
    out_scope->stage_blend_seconds = FPS_AIM_DEFAULT_STAGE_BLEND_SECONDS;

    if (weapon_type == FPS_WEAPON_AK47) {
        out_scope->enabled = true;
        out_scope->overlay = false;
        out_scope->stage_count = FPS_AIM_U32_ONE;
        out_scope->stages[FPS_AIM_U32_ZERO] = FPS_AIM_SCOPE_AK47_MAG;
        out_scope->blend_seconds = FPS_AIM_SCOPE_AK47_BLEND;
        out_scope->kick_scale = FPS_AIM_SCOPE_AK47_KICK;
        out_scope->move_scale = FPS_AIM_SCOPE_AK47_MOVE;
        out_scope->bob_scale = FPS_AIM_SCOPE_BOB_DEFAULT;
        out_scope->spread_scale = FPS_AIM_SCOPE_SPREAD_DEFAULT;
        out_scope->move_spread_degrees = FPS_AIM_SCOPE_MOVE_SPREAD_AK47;
        out_scope->allow_airborne = true;
    } else if (weapon_type == FPS_WEAPON_P90) {
        out_scope->enabled = true;
        out_scope->overlay = false;
        out_scope->stage_count = FPS_AIM_U32_ONE;
        out_scope->stages[FPS_AIM_U32_ZERO] = FPS_AIM_SCOPE_P90_MAG;
        out_scope->blend_seconds = FPS_AIM_SCOPE_P90_BLEND;
        out_scope->kick_scale = FPS_AIM_SCOPE_P90_KICK;
        out_scope->move_scale = FPS_AIM_SCOPE_P90_MOVE;
        out_scope->bob_scale = FPS_AIM_SCOPE_BOB_DEFAULT;
        out_scope->spread_scale = FPS_AIM_SCOPE_SPREAD_DEFAULT;
        out_scope->move_spread_degrees = FPS_AIM_SCOPE_MOVE_SPREAD_P90;
        out_scope->allow_airborne = true;
    } else if (weapon_type == FPS_WEAPON_GLOCK) {
        out_scope->enabled = true;
        out_scope->overlay = false;
        out_scope->stage_count = FPS_AIM_U32_ONE;
        out_scope->stages[FPS_AIM_U32_ZERO] = FPS_AIM_SCOPE_GLOCK_MAG;
        out_scope->blend_seconds = FPS_AIM_SCOPE_GLOCK_BLEND;
        out_scope->kick_scale = FPS_AIM_SCOPE_GLOCK_KICK;
        out_scope->move_scale = FPS_AIM_SCOPE_GLOCK_MOVE;
        out_scope->bob_scale = FPS_AIM_SCOPE_BOB_DEFAULT;
        out_scope->spread_scale = FPS_AIM_SCOPE_SPREAD_DEFAULT;
        out_scope->move_spread_degrees = FPS_AIM_SCOPE_MOVE_SPREAD_GLOCK;
        out_scope->allow_airborne = true;
    } else if (weapon_type == FPS_WEAPON_SNIPER) {
        out_scope->enabled = true;
        out_scope->overlay = true;
        out_scope->stage_count = FPS_AIM_U32_ONE + FPS_AIM_U32_ONE;
        out_scope->stages[FPS_AIM_U32_ZERO] = FPS_AIM_SCOPE_SNIPER_MAG_1;
        out_scope->stages[FPS_AIM_U32_ONE] = FPS_AIM_SCOPE_SNIPER_MAG_2;
        out_scope->blend_seconds = FPS_AIM_SCOPE_SNIPER_BLEND;
        out_scope->kick_scale = FPS_AIM_SCOPE_SNIPER_KICK;
        out_scope->move_scale = FPS_AIM_SCOPE_SNIPER_MOVE;
        out_scope->bob_scale = FPS_AIM_SCOPE_BOB_SNIPER;
        out_scope->spread_scale = FPS_AIM_SCOPE_SPREAD_SNIPER;
        out_scope->move_spread_degrees = FPS_AIM_SCOPE_MOVE_SPREAD_SNIPER;
        out_scope->allow_airborne = false;
    } else {
        out_scope->enabled = false;
    }
    return ENGINE_RESULT_OK;
}
