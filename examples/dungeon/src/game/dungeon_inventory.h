#ifndef GAME_DUNGEON_INVENTORY_H
#define GAME_DUNGEON_INVENTORY_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/dungeon_defs.h"
#include "game/dungeon_weapon.h"

typedef struct DungeonInventory {
    uint32_t gold;
    DungeonWeapon weapon;
    uint8_t slots[DUNGEON_INVENTORY_CAPACITY];
    uint32_t slot_count;
} DungeonInventory;

ENGINE_NODISCARD EngineResult dungeon_inventory_init(
    DungeonInventory *inventory);

ENGINE_NODISCARD EngineResult dungeon_inventory_add_gold(
    DungeonInventory *inventory,
    uint32_t amount);

ENGINE_NODISCARD EngineResult dungeon_inventory_spend_gold(
    DungeonInventory *inventory,
    uint32_t amount);

ENGINE_NODISCARD EngineResult dungeon_inventory_add_item(
    DungeonInventory *inventory,
    uint32_t item_type);

ENGINE_NODISCARD bool dungeon_inventory_has_item(
    const DungeonInventory *inventory,
    uint32_t item_type);

ENGINE_NODISCARD EngineResult dungeon_inventory_use_item(
    DungeonInventory *inventory,
    uint32_t slot_index,
    float *out_heal_amount,
    uint32_t *out_enchant_type);

ENGINE_NODISCARD EngineResult dungeon_inventory_upgrade_weapon(
    DungeonInventory *inventory);

ENGINE_NODISCARD EngineResult dungeon_inventory_get_slot(
    const DungeonInventory *inventory,
    uint32_t slot_index,
    uint32_t *out_item_type);

#endif
