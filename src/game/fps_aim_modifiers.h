#ifndef GAME_FPS_AIM_MODIFIERS_H
#define GAME_FPS_AIM_MODIFIERS_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_aim_defs.h"
#include "game/fps_aim_modifiers_defs.h"

typedef struct FpsAimModifiers {
    float spread_multiplier;
    float movement_spread_degrees;
    float kick_multiplier;
    float move_speed_multiplier;
    float bob_multiplier;
    bool suppress_sprint;
} FpsAimModifiers;

ENGINE_NODISCARD EngineResult fps_aim_modifiers_calculate(
    const FpsAimState *state,
    const FpsAimWeaponScope *scope,
    float player_speed,
    float player_max_speed,
    FpsAimModifiers *out_modifiers);

#endif
