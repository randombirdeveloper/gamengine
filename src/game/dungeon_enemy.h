#ifndef GAME_DUNGEON_ENEMY_H
#define GAME_DUNGEON_ENEMY_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/dungeon_defs.h"
#include "game/dungeon_gen.h"
#include "game/dungeon_matrix.h"
#include "math/vec3.h"

typedef struct DungeonEnemy {
    Vec3 position;
    uint32_t type;
    float health;
    float max_health;
    float damage;
    float speed;
    float attack_cooldown;
    bool is_alive;
    bool is_aggro;
} DungeonEnemy;

typedef struct DungeonEnemyPool {
    DungeonEnemy enemies[DUNGEON_MAX_ENEMIES];
    uint32_t enemy_count;
    uint32_t boss_index;
    bool boss_alive;
} DungeonEnemyPool;

ENGINE_NODISCARD EngineResult dungeon_enemy_pool_init(
    DungeonEnemyPool *pool);

ENGINE_NODISCARD EngineResult dungeon_enemy_spawn(
    DungeonEnemyPool *pool,
    Vec3 position,
    uint32_t enemy_type,
    uint32_t *out_index);

ENGINE_NODISCARD EngineResult dungeon_enemy_populate_from_gen(
    DungeonEnemyPool *pool,
    const DungeonGenResult *gen_result);

ENGINE_NODISCARD EngineResult dungeon_enemy_update_ai(
    DungeonEnemyPool *pool,
    const DungeonMatrix *matrix,
    Vec3 player_position,
    float delta_seconds,
    float *out_player_damage);

ENGINE_NODISCARD EngineResult dungeon_enemy_take_damage(
    DungeonEnemyPool *pool,
    uint32_t enemy_index,
    float damage,
    uint32_t *out_gold_drop,
    uint32_t *out_rune_drop);

ENGINE_NODISCARD uint32_t dungeon_enemy_get_alive_count(
    const DungeonEnemyPool *pool);

#endif
