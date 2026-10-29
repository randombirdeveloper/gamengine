#ifndef GAME_DUNGEON_TRAP_H
#define GAME_DUNGEON_TRAP_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/dungeon_trap_defs.h"

typedef struct DungeonTrap {
    float x;
    float y;
    uint32_t state;
    float timer;
    float damage;
    bool is_active;
} DungeonTrap;

typedef struct DungeonTrapPool {
    DungeonTrap traps[DUNGEON_MAX_TRAPS];
    uint32_t trap_count;
} DungeonTrapPool;

ENGINE_NODISCARD EngineResult dungeon_trap_pool_init(
    DungeonTrapPool *pool);

ENGINE_NODISCARD EngineResult dungeon_trap_spawn(
    DungeonTrapPool *pool,
    float x,
    float y,
    float damage);

ENGINE_NODISCARD EngineResult dungeon_trap_update(
    DungeonTrapPool *pool,
    float delta_seconds);

ENGINE_NODISCARD EngineResult dungeon_trap_check_trigger(
    DungeonTrapPool *pool,
    float entity_x,
    float entity_y,
    float *out_damage);

ENGINE_NODISCARD EngineResult dungeon_trap_render(
    const DungeonTrapPool *pool,
    uint32_t *pixels,
    uint32_t width,
    uint32_t height,
    float cam_x,
    float cam_y);

#endif
