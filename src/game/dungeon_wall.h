#ifndef GAME_DUNGEON_WALL_H
#define GAME_DUNGEON_WALL_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/dungeon_wall_defs.h"

typedef struct DungeonDestructibleWall {
    uint32_t grid_x;
    uint32_t grid_y;
    uint32_t health;
    DungeonWallState state;
    bool is_secret;
} DungeonDestructibleWall;

typedef struct DungeonWallSystem {
    DungeonDestructibleWall walls[DUNGEON_WALL_MAX_COUNT];
    uint32_t count;
} DungeonWallSystem;

ENGINE_NODISCARD EngineResult dungeon_wall_system_init(
    DungeonWallSystem *sys);

ENGINE_NODISCARD EngineResult dungeon_wall_system_add(
    DungeonWallSystem *sys,
    uint32_t x,
    uint32_t y,
    bool is_secret);

ENGINE_NODISCARD EngineResult dungeon_wall_system_hit(
    DungeonWallSystem *sys,
    uint32_t x,
    uint32_t y,
    bool *out_destroyed);

ENGINE_NODISCARD EngineResult dungeon_wall_system_calc_pulse(
    float time_sec,
    float *out_brightness);

ENGINE_NODISCARD EngineResult dungeon_wall_system_find(
    const DungeonWallSystem *sys,
    uint32_t x,
    uint32_t y,
    const DungeonDestructibleWall **out_wall);

#endif
