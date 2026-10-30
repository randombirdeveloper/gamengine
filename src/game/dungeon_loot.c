#include "game/dungeon_loot.h"
#include <math.h>
#include <stddef.h>

EngineResult dungeon_loot_system_init(DungeonLootSystem *sys)
{
    if (sys == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    sys->active_count = DUNGEON_LOOT_ZERO_U32;
    sys->total_collected_gold = DUNGEON_LOOT_ZERO_U32;
    for (uint32_t i = DUNGEON_LOOT_ZERO_U32; i < DUNGEON_LOOT_MAX_DROPS; ++i) {
        sys->drops[i].is_active = false;
        sys->drops[i].amount = DUNGEON_LOOT_ZERO_U32;
        sys->drops[i].pos_x = DUNGEON_LOOT_ZERO_F32;
        sys->drops[i].pos_y = DUNGEON_LOOT_ZERO_F32;
        sys->drops[i].lifetime = DUNGEON_LOOT_ZERO_F32;
        sys->drops[i].bob_timer = DUNGEON_LOOT_ZERO_F32;
        sys->drops[i].loot_type = DUNGEON_LOOT_TYPE_GOLD;
    }
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_loot_system_spawn(
    DungeonLootSystem *sys,
    float x,
    float y,
    uint32_t loot_type,
    uint32_t amount)
{
    if (sys == NULL || loot_type >= DUNGEON_LOOT_TYPE_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = DUNGEON_LOOT_ZERO_U32; i < DUNGEON_LOOT_MAX_DROPS; ++i) {
        if (!sys->drops[i].is_active) {
            sys->drops[i].is_active = true;
            sys->drops[i].pos_x = x;
            sys->drops[i].pos_y = y;
            sys->drops[i].loot_type = loot_type;
            sys->drops[i].amount = amount;
            sys->drops[i].lifetime = DUNGEON_LOOT_LIFETIME_MAX;
            sys->drops[i].bob_timer = DUNGEON_LOOT_ZERO_F32;
            sys->active_count += DUNGEON_LOOT_ONE_U32;
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
}

EngineResult dungeon_loot_system_update(
    DungeonLootSystem *sys,
    float delta_time)
{
    if (sys == NULL || delta_time < DUNGEON_LOOT_ZERO_F32) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = DUNGEON_LOOT_ZERO_U32; i < DUNGEON_LOOT_MAX_DROPS; ++i) {
        if (!sys->drops[i].is_active) {
            continue;
        }
        sys->drops[i].bob_timer += delta_time * DUNGEON_LOOT_BOB_SPEED;
        sys->drops[i].lifetime -= delta_time;
        if (sys->drops[i].lifetime <= DUNGEON_LOOT_ZERO_F32) {
            sys->drops[i].is_active = false;
            if (sys->active_count > DUNGEON_LOOT_ZERO_U32) {
                sys->active_count -= DUNGEON_LOOT_ONE_U32;
            }
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_loot_system_collect_near(
    DungeonLootSystem *sys,
    float px,
    float py,
    float pickup_radius,
    uint32_t *out_gold,
    uint32_t *out_health_potions,
    uint32_t *out_arrows)
{
    if (sys == NULL || out_gold == NULL || out_health_potions == NULL || out_arrows == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_gold = DUNGEON_LOOT_ZERO_U32;
    *out_health_potions = DUNGEON_LOOT_ZERO_U32;
    *out_arrows = DUNGEON_LOOT_ZERO_U32;

    float r_sq = pickup_radius * pickup_radius;

    for (uint32_t i = DUNGEON_LOOT_ZERO_U32; i < DUNGEON_LOOT_MAX_DROPS; ++i) {
        if (!sys->drops[i].is_active) {
            continue;
        }
        float dx = sys->drops[i].pos_x - px;
        float dy = sys->drops[i].pos_y - py;
        float dist_sq = (dx * dx) + (dy * dy);
        if (dist_sq <= r_sq) {
            if (sys->drops[i].loot_type == DUNGEON_LOOT_TYPE_GOLD) {
                *out_gold += sys->drops[i].amount;
                sys->total_collected_gold += sys->drops[i].amount;
            } else if (sys->drops[i].loot_type == DUNGEON_LOOT_TYPE_HEALTH_POTION) {
                *out_health_potions += sys->drops[i].amount;
            } else if (sys->drops[i].loot_type == DUNGEON_LOOT_TYPE_ARROWS) {
                *out_arrows += sys->drops[i].amount;
            }
            sys->drops[i].is_active = false;
            if (sys->active_count > DUNGEON_LOOT_ZERO_U32) {
                sys->active_count -= DUNGEON_LOOT_ONE_U32;
            }
        }
    }
    return ENGINE_RESULT_OK;
}

uint32_t dungeon_loot_get_color(uint32_t loot_type)
{
    if (loot_type == DUNGEON_LOOT_TYPE_HEALTH_POTION) {
        return DUNGEON_LOOT_COLOR_HEALTH;
    }
    if (loot_type == DUNGEON_LOOT_TYPE_MANA_POTION) {
        return DUNGEON_LOOT_COLOR_MANA;
    }
    if (loot_type == DUNGEON_LOOT_TYPE_ARROWS) {
        return DUNGEON_LOOT_COLOR_ARROWS;
    }
    return DUNGEON_LOOT_COLOR_GOLD;
}
