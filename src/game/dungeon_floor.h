#ifndef GAME_DUNGEON_FLOOR_H
#define GAME_DUNGEON_FLOOR_H

#include <stdint.h>
#include <stdbool.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/dungeon_floor_defs.h"

typedef struct DungeonFloor {
    uint32_t current_floor;
    uint32_t current_biome;
    float difficulty_multiplier;
} DungeonFloor;

ENGINE_NODISCARD EngineResult dungeon_floor_init(
    DungeonFloor *floor);

ENGINE_NODISCARD EngineResult dungeon_floor_advance(
    DungeonFloor *floor);

ENGINE_NODISCARD EngineResult dungeon_floor_get_colors(
    const DungeonFloor *floor,
    uint32_t *out_wall_color,
    uint32_t *out_floor_color);

ENGINE_NODISCARD bool dungeon_floor_is_boss_floor(
    const DungeonFloor *floor);

#endif
