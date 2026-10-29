#ifndef GAME_DUNGEON_PROJECTILE_H
#define GAME_DUNGEON_PROJECTILE_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/dungeon_matrix.h"
#include "game/dungeon_projectile_defs.h"

typedef struct DungeonProjectile {
    float x;
    float y;
    float dir_x;
    float dir_y;
    float speed;
    float damage;
    float life;
    uint32_t owner;
    uint32_t type;
    bool is_alive;
} DungeonProjectile;

typedef struct DungeonProjectilePool {
    DungeonProjectile projectiles[DUNGEON_MAX_PROJECTILES];
    uint32_t next_index;
} DungeonProjectilePool;

ENGINE_NODISCARD EngineResult dungeon_projectile_init(
    DungeonProjectilePool *pool);

ENGINE_NODISCARD EngineResult dungeon_projectile_spawn(
    DungeonProjectilePool *pool,
    float start_x,
    float start_y,
    float dir_x,
    float dir_y,
    float speed,
    float damage,
    uint32_t owner,
    uint32_t type);

ENGINE_NODISCARD EngineResult dungeon_projectile_update(
    DungeonProjectilePool *pool,
    const DungeonMatrix *matrix,
    float delta_seconds);

ENGINE_NODISCARD EngineResult dungeon_projectile_check_hit(
    DungeonProjectilePool *pool,
    float target_x,
    float target_y,
    float target_radius,
    uint32_t target_is_player,
    float *out_damage);

ENGINE_NODISCARD EngineResult dungeon_projectile_render(
    const DungeonProjectilePool *pool,
    uint32_t *pixels,
    uint32_t width,
    uint32_t height,
    float cam_x,
    float cam_y);

ENGINE_NODISCARD uint32_t dungeon_projectile_get_alive_count(
    const DungeonProjectilePool *pool);

#endif
