#include "game/fps_scope_sway.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_defs.h"
#include "math/scalar_ops.h"

EngineResult fps_scope_sway_init(FpsScopeSwayState *state)
{
    if (state == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    state->breath_time = FPS_SWAY_BREATH_CAPACITY_SEC;
    state->penalty_timer = FLOAT_ZERO;
    state->breath_state = FPS_BREATH_STATE_IDLE;
    state->last_sway_degrees = vec2_create(FLOAT_ZERO, FLOAT_ZERO);
    return ENGINE_RESULT_OK;
}

EngineResult fps_scope_sway_reset(FpsScopeSwayState *state)
{
    return fps_scope_sway_init(state);
}

static float resolve_stance_scale(uint32_t stance)
{
    if (stance == FPS_STANCE_PRONE) {
        return FPS_SWAY_STANCE_PRONE;
    }
    if (stance == FPS_STANCE_CROUCH) {
        return FPS_SWAY_STANCE_CROUCH;
    }
    return FPS_SWAY_STANCE_STAND;
}

static void update_breath_state(
    FpsScopeSwayState *state,
    const FpsScopeSwayInput *input,
    FpsScopeSwayOutput *out_output)
{
    float dt = input->delta_time;
    if (!input->aim_active || !input->breath_enabled) {
        if (state->breath_state == FPS_BREATH_STATE_HOLDING) {
            out_output->event_breath_out = true;
        }
        state->breath_time = fminf(state->breath_time + dt * FPS_SWAY_RECOVER_SCALE, FPS_SWAY_BREATH_CAPACITY_SEC);
        if (state->penalty_timer > FLOAT_ZERO) {
            state->penalty_timer = fmaxf(state->penalty_timer - dt, FLOAT_ZERO);
        }
        state->breath_state = (state->breath_time >= FPS_SWAY_BREATH_CAPACITY_SEC) ?
            FPS_BREATH_STATE_IDLE : FPS_BREATH_STATE_RECOVERING;
        return;
    }

    if (state->penalty_timer > FLOAT_ZERO) {
        state->penalty_timer -= dt;
        state->breath_state = FPS_BREATH_STATE_EXHAUSTED;
        if (state->penalty_timer <= FLOAT_ZERO) {
            state->penalty_timer = FLOAT_ZERO;
            state->breath_state = FPS_BREATH_STATE_RECOVERING;
        }
        return;
    }

    if (input->hold_breath_down) {
        float frac = state->breath_time / FPS_SWAY_BREATH_CAPACITY_SEC;
        bool can_hold = (state->breath_state == FPS_BREATH_STATE_HOLDING) ||
                        (frac >= FPS_SWAY_MIN_RESUME_FRACTION);
        if (can_hold) {
            if (state->breath_state != FPS_BREATH_STATE_HOLDING) {
                state->breath_state = FPS_BREATH_STATE_HOLDING;
                out_output->event_breath_in = true;
            }
            state->breath_time -= dt;
            if (state->breath_time <= FLOAT_ZERO) {
                state->breath_time = FLOAT_ZERO;
                state->breath_state = FPS_BREATH_STATE_EXHAUSTED;
                state->penalty_timer = FPS_SWAY_EXHALE_PENALTY_SEC;
                out_output->event_breath_out = true;
            }
        } else {
            state->breath_state = FPS_BREATH_STATE_RECOVERING;
            state->breath_time = fminf(state->breath_time + dt * FPS_SWAY_RECOVER_SCALE, FPS_SWAY_BREATH_CAPACITY_SEC);
        }
    } else {
        if (state->breath_state == FPS_BREATH_STATE_HOLDING) {
            out_output->event_breath_out = true;
        }
        state->breath_time = fminf(state->breath_time + dt * FPS_SWAY_RECOVER_SCALE, FPS_SWAY_BREATH_CAPACITY_SEC);
        state->breath_state = (state->breath_time >= FPS_SWAY_BREATH_CAPACITY_SEC) ?
            FPS_BREATH_STATE_IDLE : FPS_BREATH_STATE_RECOVERING;
    }
}

EngineResult fps_scope_sway_update(
    FpsScopeSwayState *state,
    const FpsScopeSwayInput *input,
    FpsScopeSwayOutput *out_output)
{
    if (state == NULL || input == NULL || out_output == NULL || input->delta_time < FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    *out_output = (FpsScopeSwayOutput)CORE_ZERO_INIT;
    update_breath_state(state, input, out_output);

    float stance_scale = resolve_stance_scale(input->stance);
    float move_scale = input->is_moving ? FPS_SWAY_MOVE_MULT : FPS_F32_ONE;
    float breath_mult = FPS_F32_ONE;
    if (state->breath_state == FPS_BREATH_STATE_HOLDING) {
        breath_mult = FPS_SWAY_BREATH_HOLD_MULT;
    } else if (state->breath_state == FPS_BREATH_STATE_EXHAUSTED) {
        breath_mult = FPS_SWAY_EXHALE_PENALTY_MULT;
    }

    float amp = input->base_sway_degrees * stance_scale * move_scale * breath_mult * input->blend;
    out_output->sway_degrees.x = amp * sinf(FPS_SWAY_FREQ_YAW * input->elapsed_seconds);
    out_output->sway_degrees.y = amp * sinf(FPS_SWAY_FREQ_PITCH * input->elapsed_seconds + FPS_SWAY_PHASE_PITCH);
    out_output->breath_fraction = math_clamp_f32(state->breath_time / FPS_SWAY_BREATH_CAPACITY_SEC, FLOAT_ZERO, FPS_F32_ONE);
    out_output->breath_state = state->breath_state;
    state->last_sway_degrees = out_output->sway_degrees;

    return ENGINE_RESULT_OK;
}
