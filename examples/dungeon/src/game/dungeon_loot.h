#ifndef GAME_DUNGEON_LOOT_H
#define GAME_DUNGEON_LOOT_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/dungeon_loot_defs.h"

typedef struct DungeonLootDrop {
    float pos_x;
    float pos_y;
    uint32_t loot_type;
    uint32_t amount;
    float lifetime;
    float bob_timer;
    bool is_active;
} DungeonLootDrop;

typedef struct DungeonLootSystem {
    DungeonLootDrop drops[DUNGEON_LOOT_MAX_DROPS];
    uint32_t active_count;
    uint32_t total_collected_gold;
} DungeonLootSystem;

ENGINE_NODISCARD EngineResult dungeon_loot_system_init(
    DungeonLootSystem *sys);

ENGINE_NODISCARD EngineResult dungeon_loot_system_spawn(
    DungeonLootSystem *sys,
    float x,
    float y,
    uint32_t loot_type,
    uint32_t amount);

ENGINE_NODISCARD EngineResult dungeon_loot_system_update(
    DungeonLootSystem *sys,
    float delta_time);

ENGINE_NODISCARD EngineResult dungeon_loot_system_collect_near(
    DungeonLootSystem *sys,
    float px,
    float py,
    float pickup_radius,
    uint32_t *out_gold,
    uint32_t *out_health_potions,
    uint32_t *out_arrows);

ENGINE_NODISCARD uint32_t dungeon_loot_get_color(
    uint32_t loot_type);

#endif
