#include "game/dungeon_enemy.h"
#include <math.h>
#include <string.h>

EngineResult dungeon_enemy_pool_init(DungeonEnemyPool *pool)
{
    if (pool == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(pool, (int)DUNGEON_U32_ZERO, sizeof(DungeonEnemyPool));
    pool->enemy_count = DUNGEON_U32_ZERO;
    pool->boss_index = DUNGEON_U32_ZERO;
    pool->boss_alive = false;
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_enemy_spawn(
    DungeonEnemyPool *pool,
    Vec3 position,
    uint32_t enemy_type,
    uint32_t *out_index)
{
    if (pool == NULL || out_index == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (pool->enemy_count >= DUNGEON_MAX_ENEMIES) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    uint32_t index = pool->enemy_count;
    DungeonEnemy *enemy = &pool->enemies[index];
    enemy->position = position;
    enemy->type = enemy_type;
    enemy->is_alive = true;
    enemy->is_aggro = false;
    enemy->attack_cooldown = DUNGEON_F32_ZERO;

    if (enemy_type == DUNGEON_ENEMY_TYPE_SKELETON) {
        enemy->max_health = DUNGEON_ENEMY_HP_SKELETON;
        enemy->damage = DUNGEON_ENEMY_DMG_SKELETON;
        enemy->speed = DUNGEON_ENEMY_SPEED_DEFAULT;
    } else if (enemy_type == DUNGEON_ENEMY_TYPE_GOBLIN) {
        enemy->max_health = DUNGEON_ENEMY_HP_GOBLIN;
        enemy->damage = DUNGEON_ENEMY_DMG_GOBLIN;
        enemy->speed = DUNGEON_ENEMY_SPEED_DEFAULT;
    } else if (enemy_type == DUNGEON_ENEMY_TYPE_ORC) {
        enemy->max_health = DUNGEON_ENEMY_HP_ORC;
        enemy->damage = DUNGEON_ENEMY_DMG_ORC;
        enemy->speed = DUNGEON_ENEMY_SPEED_DEFAULT;
    } else {
        enemy->max_health = DUNGEON_ENEMY_HP_BOSS;
        enemy->damage = DUNGEON_ENEMY_DMG_BOSS;
        enemy->speed = DUNGEON_ENEMY_SPEED_BOSS;
        pool->boss_index = index;
        pool->boss_alive = true;
    }
    enemy->health = enemy->max_health;
    pool->enemy_count += DUNGEON_U32_ONE;
    *out_index = index;
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_enemy_populate_from_gen(
    DungeonEnemyPool *pool,
    const DungeonGenResult *gen_result)
{
    if (pool == NULL || gen_result == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult status = dungeon_enemy_pool_init(pool);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    uint32_t ignored_idx = DUNGEON_U32_ZERO;
    for (uint32_t room_idx = DUNGEON_U32_ONE; room_idx + DUNGEON_U32_ONE < gen_result->room_count; room_idx += DUNGEON_U32_ONE) {
        const DungeonRoom *room = &gen_result->rooms[room_idx];
        float spawn_world_x = DUNGEON_F32_ZERO;
        float spawn_world_y = DUNGEON_F32_ZERO;
        engine_result_ignore(dungeon_matrix_tile_to_world(room->center_x, room->center_y, &spawn_world_x, &spawn_world_y));
        Vec3 spawn_pos = vec3_create(spawn_world_x, spawn_world_y, DUNGEON_F32_ZERO);
        uint32_t enemy_type = room_idx % DUNGEON_U32_THREE;
        engine_result_ignore(dungeon_enemy_spawn(pool, spawn_pos, enemy_type, &ignored_idx));
    }
    float boss_world_x = DUNGEON_F32_ZERO;
    float boss_world_y = DUNGEON_F32_ZERO;
    engine_result_ignore(dungeon_matrix_tile_to_world(gen_result->boss_tile_x, gen_result->boss_tile_y, &boss_world_x, &boss_world_y));
    Vec3 boss_pos = vec3_create(boss_world_x, boss_world_y, DUNGEON_F32_ZERO);
    return dungeon_enemy_spawn(pool, boss_pos, DUNGEON_ENEMY_TYPE_BOSS, &ignored_idx);
}

EngineResult dungeon_enemy_update_ai(
    DungeonEnemyPool *pool,
    const DungeonMatrix *matrix,
    Vec3 player_position,
    float delta_seconds,
    float *out_player_damage)
{
    if (pool == NULL || matrix == NULL || out_player_damage == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_player_damage = DUNGEON_F32_ZERO;
    for (uint32_t enemy_index = DUNGEON_U32_ZERO; enemy_index < pool->enemy_count; enemy_index += DUNGEON_U32_ONE) {
        DungeonEnemy *enemy = &pool->enemies[enemy_index];
        if (!enemy->is_alive) {
            continue;
        }
        if (enemy->attack_cooldown > DUNGEON_F32_ZERO) {
            enemy->attack_cooldown -= delta_seconds;
        }
        float diff_x = player_position.x - enemy->position.x;
        float diff_y = player_position.y - enemy->position.y;
        float distance = sqrtf((diff_x * diff_x) + (diff_y * diff_y));

        if (distance <= DUNGEON_ENEMY_AGGRO_RADIUS) {
            enemy->is_aggro = true;
        }
        float attack_range = (enemy->type == DUNGEON_ENEMY_TYPE_BOSS) ? DUNGEON_ENEMY_BOSS_ATTACK_RADIUS : DUNGEON_ENEMY_ATTACK_RADIUS;
        if (enemy->is_aggro && distance > attack_range && distance > DUNGEON_F32_ZERO) {
            float normal_x = diff_x / distance;
            float normal_y = diff_y / distance;
            float next_x = enemy->position.x + (normal_x * enemy->speed * delta_seconds);
            float next_y = enemy->position.y + (normal_y * enemy->speed * delta_seconds);
            if (!dungeon_matrix_is_solid_at_world(matrix, next_x, enemy->position.y)) {
                enemy->position.x = next_x;
            }
            if (!dungeon_matrix_is_solid_at_world(matrix, enemy->position.x, next_y)) {
                enemy->position.y = next_y;
            }
        } else if (enemy->is_aggro && distance <= attack_range && enemy->attack_cooldown <= DUNGEON_F32_ZERO) {
            *out_player_damage += enemy->damage;
            enemy->attack_cooldown = DUNGEON_ENEMY_ATTACK_COOLDOWN;
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_enemy_take_damage(
    DungeonEnemyPool *pool,
    uint32_t enemy_index,
    float damage,
    uint32_t *out_gold_drop,
    uint32_t *out_rune_drop)
{
    if (pool == NULL || out_gold_drop == NULL || out_rune_drop == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (enemy_index >= pool->enemy_count) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    DungeonEnemy *enemy = &pool->enemies[enemy_index];
    if (!enemy->is_alive) {
        *out_gold_drop = DUNGEON_U32_ZERO;
        *out_rune_drop = DUNGEON_ITEM_TYPE_NONE;
        return ENGINE_RESULT_OK;
    }
    enemy->health -= damage;
    if (enemy->health <= DUNGEON_F32_ZERO) {
        enemy->health = DUNGEON_F32_ZERO;
        enemy->is_alive = false;
        if (enemy->type == DUNGEON_ENEMY_TYPE_BOSS) {
            pool->boss_alive = false;
            *out_gold_drop = DUNGEON_DROP_GOLD_BOSS;
            *out_rune_drop = DUNGEON_ITEM_TYPE_RUNE_VOID;
        } else if (enemy->type == DUNGEON_ENEMY_TYPE_ORC) {
            *out_gold_drop = DUNGEON_DROP_GOLD_ORC;
            *out_rune_drop = DUNGEON_ITEM_TYPE_RUNE_LIGHTNING;
        } else if (enemy->type == DUNGEON_ENEMY_TYPE_GOBLIN) {
            *out_gold_drop = DUNGEON_DROP_GOLD_GOBLIN;
            *out_rune_drop = DUNGEON_ITEM_TYPE_RUNE_FIRE;
        } else {
            *out_gold_drop = DUNGEON_DROP_GOLD_SKELETON;
            *out_rune_drop = DUNGEON_ITEM_TYPE_POTION_HEALTH;
        }
    } else {
        *out_gold_drop = DUNGEON_U32_ZERO;
        *out_rune_drop = DUNGEON_ITEM_TYPE_NONE;
    }
    return ENGINE_RESULT_OK;
}

uint32_t dungeon_enemy_get_alive_count(const DungeonEnemyPool *pool)
{
    if (pool == NULL) {
        return DUNGEON_U32_ZERO;
    }
    uint32_t alive_count = DUNGEON_U32_ZERO;
    for (uint32_t enemy_index = DUNGEON_U32_ZERO; enemy_index < pool->enemy_count; enemy_index += DUNGEON_U32_ONE) {
        if (pool->enemies[enemy_index].is_alive) {
            alive_count += DUNGEON_U32_ONE;
        }
    }
    return alive_count;
}
