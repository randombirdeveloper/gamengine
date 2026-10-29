#ifndef GAME_DUNGEON_SHAKE_H
#define GAME_DUNGEON_SHAKE_H

#include <stddef.h>

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/dungeon_shake_defs.h"

typedef struct DungeonShake {
    float trauma;
    float time;
} DungeonShake;

ENGINE_NODISCARD EngineResult dungeon_shake_init(
    DungeonShake *shake);

ENGINE_NODISCARD EngineResult dungeon_shake_add_trauma(
    DungeonShake *shake,
    float amount);

ENGINE_NODISCARD EngineResult dungeon_shake_update(
    DungeonShake *shake,
    float delta_seconds);

ENGINE_NODISCARD EngineResult dungeon_shake_get_offset(
    const DungeonShake *shake,
    float *out_offset_x,
    float *out_offset_y);

#endif
