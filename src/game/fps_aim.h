#ifndef GAME_FPS_AIM_H
#define GAME_FPS_AIM_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_aim_defs.h"

ENGINE_NODISCARD EngineResult fps_aim_state_init(FpsAimState *state);

ENGINE_NODISCARD EngineResult fps_aim_state_reset(FpsAimState *state);

ENGINE_NODISCARD EngineResult fps_aim_update(
    FpsAimState *state,
    const FpsAimInput *input,
    const FpsAimWeaponScope *scope,
    const FpsAimSettings *settings,
    uint32_t current_weapon_type,
    bool force_exit,
    bool deny_enter,
    float delta_time);

float fps_aim_get_current_magnification(
    const FpsAimState *state,
    const FpsAimWeaponScope *scope);

ENGINE_NODISCARD EngineResult fps_aim_get_default_weapon_scope(
    uint32_t weapon_type,
    FpsAimWeaponScope *out_scope);

#endif
