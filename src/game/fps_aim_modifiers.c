#include "game/fps_aim_modifiers.h"
#include <math.h>
#include "core/core_defs.h"

static float smoothstep_unit(float x)
{
    if (x <= FPS_AIM_BLEND_MIN) {
        return FPS_AIM_BLEND_MIN;
    }
    if (x >= FPS_AIM_BLEND_MAX) {
        return FPS_AIM_BLEND_MAX;
    }
    return x * x * (FPS_AIM_MOD_THREE - FPS_AIM_MOD_TWO * x);
}

EngineResult fps_aim_modifiers_calculate(
    const FpsAimState *state,
    const FpsAimWeaponScope *scope,
    float player_speed,
    float player_max_speed,
    FpsAimModifiers *out_modifiers)
{
    if (out_modifiers == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    out_modifiers->spread_multiplier = FPS_AIM_MOD_IDENTITY;
    out_modifiers->movement_spread_degrees = FLOAT_ZERO;
    out_modifiers->kick_multiplier = FPS_AIM_MOD_IDENTITY;
    out_modifiers->move_speed_multiplier = FPS_AIM_MOD_IDENTITY;
    out_modifiers->bob_multiplier = FPS_AIM_MOD_IDENTITY;
    out_modifiers->suppress_sprint = false;

    if (state == NULL || scope == NULL || !scope->enabled) {
        return ENGINE_RESULT_OK;
    }

    float t = smoothstep_unit(state->blend);
    out_modifiers->spread_multiplier = FPS_AIM_MOD_IDENTITY + (scope->spread_scale - FPS_AIM_MOD_IDENTITY) * t;
    if (out_modifiers->spread_multiplier < FPS_AIM_MOD_MIN_SPREAD) {
        out_modifiers->spread_multiplier = FPS_AIM_MOD_MIN_SPREAD;
    }
    out_modifiers->kick_multiplier = FPS_AIM_MOD_IDENTITY + (scope->kick_scale - FPS_AIM_MOD_IDENTITY) * t;
    out_modifiers->move_speed_multiplier = FPS_AIM_MOD_IDENTITY + (scope->move_scale - FPS_AIM_MOD_IDENTITY) * t;
    out_modifiers->bob_multiplier = FPS_AIM_MOD_IDENTITY + (scope->bob_scale - FPS_AIM_MOD_IDENTITY) * t;

    if (player_max_speed > FLOAT_ZERO && player_speed > FLOAT_ZERO) {
        float speed_ratio = player_speed / player_max_speed;
        if (speed_ratio > FPS_AIM_MOD_IDENTITY) {
            speed_ratio = FPS_AIM_MOD_IDENTITY;
        }
        out_modifiers->movement_spread_degrees = scope->move_spread_degrees * speed_ratio * t;
    }

    out_modifiers->suppress_sprint = (state->blend >= FPS_AIM_AIMED_THRESHOLD);
    return ENGINE_RESULT_OK;
}
