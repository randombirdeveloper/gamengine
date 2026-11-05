#include "game/dungeon_trap.h"
#include <math.h>
#include "game/dungeon_defs.h"

EngineResult dungeon_trap_pool_init(DungeonTrapPool *pool)
{
    if (pool == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = DUNGEON_U32_ZERO; i < DUNGEON_MAX_TRAPS; ++i) {
        pool->traps[i].x = DUNGEON_F32_ZERO;
        pool->traps[i].y = DUNGEON_F32_ZERO;
        pool->traps[i].state = DUNGEON_TRAP_STATE_ARMED;
        pool->traps[i].timer = DUNGEON_F32_ZERO;
        pool->traps[i].damage = DUNGEON_F32_ZERO;
        pool->traps[i].is_active = false;
    }
    pool->trap_count = DUNGEON_U32_ZERO;
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_trap_spawn(
    DungeonTrapPool *pool,
    float x,
    float y,
    float damage)
{
    if (pool == NULL || pool->trap_count >= DUNGEON_MAX_TRAPS) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    uint32_t idx = pool->trap_count;
    pool->trap_count += DUNGEON_U32_ONE;

    pool->traps[idx].x = x;
    pool->traps[idx].y = y;
    pool->traps[idx].state = DUNGEON_TRAP_STATE_ARMED;
    pool->traps[idx].timer = DUNGEON_F32_ZERO;
    pool->traps[idx].damage = (damage <= DUNGEON_F32_ZERO) ? DUNGEON_TRAP_DAMAGE_DEFAULT : damage;
    pool->traps[idx].is_active = true;
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_trap_update(DungeonTrapPool *pool, float delta_seconds)
{
    if (pool == NULL || delta_seconds < DUNGEON_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = DUNGEON_U32_ZERO; i < pool->trap_count; ++i) {
        if (!pool->traps[i].is_active) {
            continue;
        }
        if (pool->traps[i].state == DUNGEON_TRAP_STATE_COOLDOWN) {
            pool->traps[i].timer -= delta_seconds;
            if (pool->traps[i].timer <= DUNGEON_F32_ZERO) {
                pool->traps[i].state = DUNGEON_TRAP_STATE_ARMED;
                pool->traps[i].timer = DUNGEON_F32_ZERO;
            }
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_trap_check_trigger(
    DungeonTrapPool *pool,
    float entity_x,
    float entity_y,
    float *out_damage)
{
    if (pool == NULL || out_damage == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_damage = DUNGEON_F32_ZERO;
    for (uint32_t i = DUNGEON_U32_ZERO; i < pool->trap_count; ++i) {
        if (!pool->traps[i].is_active || pool->traps[i].state != DUNGEON_TRAP_STATE_ARMED) {
            continue;
        }
        float dx = pool->traps[i].x - entity_x;
        float dy = pool->traps[i].y - entity_y;
        float dist_sq = (dx * dx) + (dy * dy);
        if (dist_sq <= (DUNGEON_TRAP_TRIGGER_RADIUS * DUNGEON_TRAP_TRIGGER_RADIUS)) {
            *out_damage += pool->traps[i].damage;
            pool->traps[i].state = DUNGEON_TRAP_STATE_COOLDOWN;
            pool->traps[i].timer = DUNGEON_TRAP_COOLDOWN_DEFAULT;
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_trap_render(
    const DungeonTrapPool *pool,
    uint32_t *pixels,
    uint32_t width,
    uint32_t height,
    float cam_x,
    float cam_y)
{
    if (pool == NULL || pixels == NULL || width == DUNGEON_U32_ZERO || height == DUNGEON_U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = DUNGEON_U32_ZERO; i < pool->trap_count; ++i) {
        if (!pool->traps[i].is_active) {
            continue;
        }
        int32_t sx = (int32_t)(pool->traps[i].x - cam_x) - DUNGEON_TRAP_HALF_SIZE;
        int32_t sy = (int32_t)(pool->traps[i].y - cam_y) - DUNGEON_TRAP_HALF_SIZE;
        uint32_t col = (pool->traps[i].state == DUNGEON_TRAP_STATE_ARMED) ? DUNGEON_HEX_TRAP_ARMED :
                       (pool->traps[i].state == DUNGEON_TRAP_STATE_TRIGGERED) ? DUNGEON_HEX_TRAP_TRIGGERED : DUNGEON_HEX_TRAP_COOLDOWN;

        for (int32_t dy = DUNGEON_I32_ZERO; dy < DUNGEON_TRAP_RENDER_SIZE; ++dy) {
            int32_t py = sy + dy;
            if (py < DUNGEON_I32_ZERO || py >= (int32_t)height) {
                continue;
            }
            size_t row_start = (size_t)py * (size_t)width;
            for (int32_t dx = DUNGEON_I32_ZERO; dx < DUNGEON_TRAP_RENDER_SIZE; ++dx) {
                int32_t px = sx + dx;
                if (px < DUNGEON_I32_ZERO || px >= (int32_t)width) {
                    continue;
                }
                if (dx == DUNGEON_I32_ZERO || dx == DUNGEON_TRAP_RENDER_SIZE - DUNGEON_TRAP_OFFSET_LAST ||
                    dy == DUNGEON_I32_ZERO || dy == DUNGEON_TRAP_RENDER_SIZE - DUNGEON_TRAP_OFFSET_LAST || dx == dy) {
                    pixels[row_start + (size_t)px] = col;
                }
            }
        }
    }
    return ENGINE_RESULT_OK;
}
