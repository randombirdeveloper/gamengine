#ifndef GAME_FPS_MONSTER_SCALING_H
#define GAME_FPS_MONSTER_SCALING_H

#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_monster_scaling_defs.h"

ENGINE_NODISCARD uint32_t fps_monster_scaling_scale_health(
    uint32_t base_hp,
    uint32_t progression_level);

ENGINE_NODISCARD uint32_t fps_monster_scaling_scale_damage(
    uint32_t base_damage,
    uint32_t progression_level);

ENGINE_NODISCARD float fps_monster_scaling_scale_speed(
    float base_speed,
    uint32_t progression_level);

#endif
