#include "game/dungeon_chest.h"
#include <stddef.h>

EngineResult dungeon_chest_init(
    DungeonChest *chest,
    int32_t x,
    int32_t y,
    uint32_t chest_type,
    bool requires_key)
{
    if (chest == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    chest->tile_x = x;
    chest->tile_y = y;
    chest->chest_type = chest_type;
    chest->requires_key = requires_key;
    chest->state = requires_key ? DUNGEON_CHEST_STATE_LOCKED : DUNGEON_CHEST_STATE_CLOSED;
    chest->item_reward = DUNGEON_CHEST_ZERO_U32;

    if (chest_type == DUNGEON_CHEST_TYPE_WOODEN) {
        chest->gold_reward = DUNGEON_CHEST_GOLD_WOODEN;
    } else if (chest_type == DUNGEON_CHEST_TYPE_IRON) {
        chest->gold_reward = DUNGEON_CHEST_GOLD_IRON;
    } else if (chest_type == DUNGEON_CHEST_TYPE_GOLDEN) {
        chest->gold_reward = DUNGEON_CHEST_GOLD_GOLDEN;
    } else {
        chest->gold_reward = DUNGEON_CHEST_GOLD_MYSTIC;
    }

    return ENGINE_RESULT_OK;
}

EngineResult dungeon_chest_open(
    DungeonChest *chest,
    bool has_key,
    uint32_t *out_gold,
    uint32_t *out_item)
{
    if (chest == NULL || out_gold == NULL || out_item == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (chest->state == DUNGEON_CHEST_STATE_OPENED) {
        *out_gold = DUNGEON_CHEST_ZERO_U32;
        *out_item = DUNGEON_CHEST_ZERO_U32;
        return ENGINE_RESULT_OK;
    }
    if (chest->state == DUNGEON_CHEST_STATE_LOCKED && !has_key) {
        *out_gold = DUNGEON_CHEST_ZERO_U32;
        *out_item = DUNGEON_CHEST_ZERO_U32;
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    chest->state = DUNGEON_CHEST_STATE_OPENED;
    *out_gold = chest->gold_reward;
    *out_item = chest->item_reward;
    return ENGINE_RESULT_OK;
}

uint32_t dungeon_chest_get_color(uint32_t chest_type)
{
    if (chest_type == DUNGEON_CHEST_TYPE_WOODEN) {
        return DUNGEON_CHEST_COLOR_WOODEN;
    }
    if (chest_type == DUNGEON_CHEST_TYPE_IRON) {
        return DUNGEON_CHEST_COLOR_IRON;
    }
    if (chest_type == DUNGEON_CHEST_TYPE_GOLDEN) {
        return DUNGEON_CHEST_COLOR_GOLDEN;
    }
    return DUNGEON_CHEST_COLOR_MYSTIC;
}

EngineResult dungeon_chest_system_init(DungeonChestSystem *sys)
{
    if (sys == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    sys->count = DUNGEON_CHEST_ZERO_U32;
    sys->total_opened = DUNGEON_CHEST_ZERO_U32;
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_chest_system_add(
    DungeonChestSystem *sys,
    const DungeonChest *chest)
{
    if (sys == NULL || chest == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (sys->count >= DUNGEON_CHEST_MAX_COUNT) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    sys->chests[sys->count] = *chest;
    sys->count += DUNGEON_CHEST_ONE_U32;
    return ENGINE_RESULT_OK;
}

DungeonChest *dungeon_chest_system_find_at(
    DungeonChestSystem *sys,
    int32_t x,
    int32_t y)
{
    if (sys == NULL) {
        return NULL;
    }
    for (uint32_t i = DUNGEON_CHEST_ZERO_U32; i < sys->count; ++i) {
        if (sys->chests[i].tile_x == x && sys->chests[i].tile_y == y) {
            return &sys->chests[i];
        }
    }
    return NULL;
}

EngineResult dungeon_chest_system_open_at(
    DungeonChestSystem *sys,
    int32_t x,
    int32_t y,
    bool has_key,
    uint32_t *out_gold,
    uint32_t *out_item)
{
    if (sys == NULL || out_gold == NULL || out_item == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    DungeonChest *chest = dungeon_chest_system_find_at(sys, x, y);
    if (chest == NULL) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    EngineResult res = dungeon_chest_open(chest, has_key, out_gold, out_item);
    if (res == ENGINE_RESULT_OK) {
        sys->total_opened += DUNGEON_CHEST_ONE_U32;
    }
    return res;
}
