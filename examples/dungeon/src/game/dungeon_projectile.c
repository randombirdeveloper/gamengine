#include "game/dungeon_projectile.h"
#include <math.h>
#include "game/dungeon_defs.h"

EngineResult dungeon_projectile_init(DungeonProjectilePool *pool)
{
    if (pool == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = DUNGEON_U32_ZERO; i < DUNGEON_MAX_PROJECTILES; ++i) {
        pool->projectiles[i].x = DUNGEON_F32_ZERO;
        pool->projectiles[i].y = DUNGEON_F32_ZERO;
        pool->projectiles[i].dir_x = DUNGEON_F32_ZERO;
        pool->projectiles[i].dir_y = DUNGEON_F32_ZERO;
        pool->projectiles[i].speed = DUNGEON_F32_ZERO;
        pool->projectiles[i].damage = DUNGEON_F32_ZERO;
        pool->projectiles[i].life = DUNGEON_F32_ZERO;
        pool->projectiles[i].owner = DUNGEON_U32_ZERO;
        pool->projectiles[i].type = DUNGEON_U32_ZERO;
        pool->projectiles[i].is_alive = false;
    }
    pool->next_index = DUNGEON_U32_ZERO;
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_projectile_spawn(
    DungeonProjectilePool *pool,
    float start_x,
    float start_y,
    float dir_x,
    float dir_y,
    float speed,
    float damage,
    uint32_t owner,
    uint32_t type)
{
    if (pool == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float len_sq = (dir_x * dir_x) + (dir_y * dir_y);
    if (len_sq <= DUNGEON_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float inv_len = DUNGEON_F32_ONE / sqrtf(len_sq);
    uint32_t slot = pool->next_index;
    pool->next_index = (pool->next_index + DUNGEON_U32_ONE) % DUNGEON_MAX_PROJECTILES;

    pool->projectiles[slot].x = start_x;
    pool->projectiles[slot].y = start_y;
    pool->projectiles[slot].dir_x = dir_x * inv_len;
    pool->projectiles[slot].dir_y = dir_y * inv_len;
    pool->projectiles[slot].speed = speed;
    pool->projectiles[slot].damage = damage;
    pool->projectiles[slot].life = DUNGEON_PROJECTILE_LIFETIME_DEFAULT;
    pool->projectiles[slot].owner = owner;
    pool->projectiles[slot].type = type;
    pool->projectiles[slot].is_alive = true;
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_projectile_update(
    DungeonProjectilePool *pool,
    const DungeonMatrix *matrix,
    float delta_seconds)
{
    if (pool == NULL || matrix == NULL || delta_seconds < DUNGEON_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = DUNGEON_U32_ZERO; i < DUNGEON_MAX_PROJECTILES; ++i) {
        if (!pool->projectiles[i].is_alive) {
            continue;
        }
        pool->projectiles[i].life -= delta_seconds;
        if (pool->projectiles[i].life <= DUNGEON_F32_ZERO) {
            pool->projectiles[i].is_alive = false;
            continue;
        }
        float next_x = pool->projectiles[i].x + (pool->projectiles[i].dir_x * pool->projectiles[i].speed * delta_seconds);
        float next_y = pool->projectiles[i].y + (pool->projectiles[i].dir_y * pool->projectiles[i].speed * delta_seconds);

        if (dungeon_matrix_is_solid_at_world(matrix, next_x, next_y)) {
            pool->projectiles[i].is_alive = false;
            continue;
        }
        pool->projectiles[i].x = next_x;
        pool->projectiles[i].y = next_y;
    }
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_projectile_check_hit(
    DungeonProjectilePool *pool,
    float target_x,
    float target_y,
    float target_radius,
    uint32_t target_is_player,
    float *out_damage)
{
    if (pool == NULL || out_damage == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_damage = DUNGEON_F32_ZERO;
    uint32_t expected_owner = target_is_player ? DUNGEON_PROJECTILE_OWNER_ENEMY : DUNGEON_PROJECTILE_OWNER_PLAYER;

    for (uint32_t i = DUNGEON_U32_ZERO; i < DUNGEON_MAX_PROJECTILES; ++i) {
        if (!pool->projectiles[i].is_alive || pool->projectiles[i].owner != expected_owner) {
            continue;
        }
        float dx = pool->projectiles[i].x - target_x;
        float dy = pool->projectiles[i].y - target_y;
        float dist_sq = (dx * dx) + (dy * dy);
        float hit_dist = target_radius + DUNGEON_PROJECTILE_HIT_RADIUS;
        if (dist_sq <= (hit_dist * hit_dist)) {
            *out_damage += pool->projectiles[i].damage;
            pool->projectiles[i].is_alive = false;
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_projectile_render(
    const DungeonProjectilePool *pool,
    uint32_t *pixels,
    uint32_t width,
    uint32_t height,
    float cam_x,
    float cam_y)
{
    if (pool == NULL || pixels == NULL || width == DUNGEON_U32_ZERO || height == DUNGEON_U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = DUNGEON_U32_ZERO; i < DUNGEON_MAX_PROJECTILES; ++i) {
        if (!pool->projectiles[i].is_alive) {
            continue;
        }
        int32_t sx = (int32_t)(pool->projectiles[i].x - cam_x);
        int32_t sy = (int32_t)(pool->projectiles[i].y - cam_y);
        uint32_t color = (pool->projectiles[i].type == DUNGEON_PROJECTILE_TYPE_FIREBALL) ?
            DUNGEON_HEX_PROJECTILE_FIREBALL : DUNGEON_HEX_PROJECTILE_ARROW;

        for (int32_t dy = DUNGEON_I32_ZERO; dy < DUNGEON_PROJECTILE_RENDER_SIZE; ++dy) {
            int32_t py = sy + dy;
            if (py < DUNGEON_I32_ZERO || py >= (int32_t)height) {
                continue;
            }
            size_t row_start = (size_t)py * (size_t)width;
            for (int32_t dx = DUNGEON_I32_ZERO; dx < DUNGEON_PROJECTILE_RENDER_SIZE; ++dx) {
                int32_t px = sx + dx;
                if (px < DUNGEON_I32_ZERO || px >= (int32_t)width) {
                    continue;
                }
                pixels[row_start + (size_t)px] = color;
            }
        }
    }
    return ENGINE_RESULT_OK;
}

uint32_t dungeon_projectile_get_alive_count(const DungeonProjectilePool *pool)
{
    if (pool == NULL) {
        return DUNGEON_U32_ZERO;
    }
    uint32_t count = DUNGEON_U32_ZERO;
    for (uint32_t i = DUNGEON_U32_ZERO; i < DUNGEON_MAX_PROJECTILES; ++i) {
        if (pool->projectiles[i].is_alive) {
            count += DUNGEON_U32_ONE;
        }
    }
    return count;
}
