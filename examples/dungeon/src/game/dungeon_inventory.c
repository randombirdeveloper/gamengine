#include "game/dungeon_inventory.h"
#include <string.h>

EngineResult dungeon_inventory_init(DungeonInventory *inventory)
{
    if (inventory == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(inventory, (int)DUNGEON_U32_ZERO, sizeof(DungeonInventory));
    inventory->gold = DUNGEON_U32_ZERO;
    inventory->slot_count = DUNGEON_U32_ZERO;
    return dungeon_weapon_init(&inventory->weapon);
}

EngineResult dungeon_inventory_add_gold(DungeonInventory *inventory, uint32_t amount)
{
    if (inventory == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    inventory->gold += amount;
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_inventory_spend_gold(DungeonInventory *inventory, uint32_t amount)
{
    if (inventory == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (inventory->gold < amount) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    inventory->gold -= amount;
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_inventory_add_item(DungeonInventory *inventory, uint32_t item_type)
{
    if (inventory == NULL || item_type == DUNGEON_ITEM_TYPE_NONE) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (inventory->slot_count >= DUNGEON_INVENTORY_CAPACITY) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    inventory->slots[inventory->slot_count] = (uint8_t)item_type;
    inventory->slot_count += DUNGEON_U32_ONE;
    return ENGINE_RESULT_OK;
}

bool dungeon_inventory_has_item(const DungeonInventory *inventory, uint32_t item_type)
{
    if (inventory == NULL) {
        return false;
    }
    for (uint32_t slot_index = DUNGEON_U32_ZERO; slot_index < inventory->slot_count; slot_index += DUNGEON_U32_ONE) {
        if ((uint32_t)inventory->slots[slot_index] == item_type) {
            return true;
        }
    }
    return false;
}

static void remove_slot_at(DungeonInventory *inventory, uint32_t slot_index)
{
    for (uint32_t next_index = slot_index; next_index + DUNGEON_U32_ONE < inventory->slot_count; next_index += DUNGEON_U32_ONE) {
        inventory->slots[next_index] = inventory->slots[next_index + DUNGEON_U32_ONE];
    }
    inventory->slot_count -= DUNGEON_U32_ONE;
    inventory->slots[inventory->slot_count] = (uint8_t)DUNGEON_ITEM_TYPE_NONE;
}

EngineResult dungeon_inventory_use_item(
    DungeonInventory *inventory,
    uint32_t slot_index,
    float *out_heal_amount,
    uint32_t *out_enchant_type)
{
    if (inventory == NULL || out_heal_amount == NULL || out_enchant_type == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (slot_index >= inventory->slot_count) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    uint32_t item_type = (uint32_t)inventory->slots[slot_index];
    *out_heal_amount = DUNGEON_F32_ZERO;
    *out_enchant_type = DUNGEON_ENCHANT_NONE;

    if (item_type == DUNGEON_ITEM_TYPE_POTION_HEALTH) {
        *out_heal_amount = DUNGEON_POTION_HEAL_AMOUNT;
    } else if (item_type == DUNGEON_ITEM_TYPE_RUNE_FIRE) {
        *out_enchant_type = DUNGEON_ENCHANT_FIRE;
        engine_result_ignore(dungeon_weapon_set_enchantment(&inventory->weapon, DUNGEON_ENCHANT_FIRE));
    } else if (item_type == DUNGEON_ITEM_TYPE_RUNE_ICE) {
        *out_enchant_type = DUNGEON_ENCHANT_ICE;
        engine_result_ignore(dungeon_weapon_set_enchantment(&inventory->weapon, DUNGEON_ENCHANT_ICE));
    } else if (item_type == DUNGEON_ITEM_TYPE_RUNE_LIGHTNING) {
        *out_enchant_type = DUNGEON_ENCHANT_LIGHTNING;
        engine_result_ignore(dungeon_weapon_set_enchantment(&inventory->weapon, DUNGEON_ENCHANT_LIGHTNING));
    } else if (item_type == DUNGEON_ITEM_TYPE_RUNE_POISON) {
        *out_enchant_type = DUNGEON_ENCHANT_POISON;
        engine_result_ignore(dungeon_weapon_set_enchantment(&inventory->weapon, DUNGEON_ENCHANT_POISON));
    } else if (item_type == DUNGEON_ITEM_TYPE_RUNE_VOID) {
        *out_enchant_type = DUNGEON_ENCHANT_VOID;
        engine_result_ignore(dungeon_weapon_set_enchantment(&inventory->weapon, DUNGEON_ENCHANT_VOID));
    }
    remove_slot_at(inventory, slot_index);
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_inventory_upgrade_weapon(DungeonInventory *inventory)
{
    if (inventory == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!dungeon_weapon_can_upgrade(&inventory->weapon, inventory->gold)) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    uint32_t cost = dungeon_weapon_get_upgrade_cost(&inventory->weapon);
    EngineResult status = dungeon_inventory_spend_gold(inventory, cost);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    return dungeon_weapon_upgrade(&inventory->weapon);
}

EngineResult dungeon_inventory_get_slot(
    const DungeonInventory *inventory,
    uint32_t slot_index,
    uint32_t *out_item_type)
{
    if (inventory == NULL || out_item_type == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (slot_index >= inventory->slot_count) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    *out_item_type = (uint32_t)inventory->slots[slot_index];
    return ENGINE_RESULT_OK;
}
