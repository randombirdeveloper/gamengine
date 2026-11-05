#ifndef GAME_DUNGEON_CHEST_H
#define GAME_DUNGEON_CHEST_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/dungeon_chest_defs.h"

typedef struct DungeonChest {
    int32_t tile_x;
    int32_t tile_y;
    uint32_t chest_type;
    DungeonChestState state;
    uint32_t gold_reward;
    uint32_t item_reward;
    bool requires_key;
} DungeonChest;

typedef struct DungeonChestSystem {
    DungeonChest chests[DUNGEON_CHEST_MAX_COUNT];
    uint32_t count;
    uint32_t total_opened;
} DungeonChestSystem;

ENGINE_NODISCARD EngineResult dungeon_chest_init(
    DungeonChest *chest,
    int32_t x,
    int32_t y,
    uint32_t chest_type,
    bool requires_key);

ENGINE_NODISCARD EngineResult dungeon_chest_open(
    DungeonChest *chest,
    bool has_key,
    uint32_t *out_gold,
    uint32_t *out_item);

ENGINE_NODISCARD uint32_t dungeon_chest_get_color(
    uint32_t chest_type);

ENGINE_NODISCARD EngineResult dungeon_chest_system_init(
    DungeonChestSystem *sys);

ENGINE_NODISCARD EngineResult dungeon_chest_system_add(
    DungeonChestSystem *sys,
    const DungeonChest *chest);

ENGINE_NODISCARD DungeonChest *dungeon_chest_system_find_at(
    DungeonChestSystem *sys,
    int32_t x,
    int32_t y);

ENGINE_NODISCARD EngineResult dungeon_chest_system_open_at(
    DungeonChestSystem *sys,
    int32_t x,
    int32_t y,
    bool has_key,
    uint32_t *out_gold,
    uint32_t *out_item);

#endif
