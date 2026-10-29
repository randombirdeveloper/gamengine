#ifndef INVENTORY_SYSTEM_H
#define INVENTORY_SYSTEM_H

#include "gameplay/gameplay_defs.h"
#include "memory/allocator.h"

typedef struct InventoryContainer
{
    Allocator *allocator;
    uint32_t capacity;
    float max_weight;
    float current_weight;
    InventorySlot slots[GAMEPLAY_INVENTORY_CAPACITY_MAX];
} InventoryContainer;

EngineResult inventory_init(
    InventoryContainer *inv,
    Allocator *allocator,
    uint32_t capacity,
    float max_weight);

EngineResult inventory_cleanup(
    InventoryContainer *inv);

EngineResult inventory_add_item(
    InventoryContainer *inv,
    const InventoryItem *item,
    uint32_t *out_slot_idx);

EngineResult inventory_remove_item(
    InventoryContainer *inv,
    uint32_t slot_idx,
    uint32_t count);

EngineResult inventory_split_stack(
    InventoryContainer *inv,
    uint32_t from_slot,
    uint32_t to_slot,
    uint32_t count);

EngineResult inventory_swap_slots(
    InventoryContainer *inv,
    uint32_t slot_a,
    uint32_t slot_b);

EngineResult inventory_find_item_by_id(
    const InventoryContainer *inv,
    uint32_t item_id,
    uint32_t *out_slot_idx);

EngineResult inventory_get_slot(
    const InventoryContainer *inv,
    uint32_t slot_idx,
    const InventorySlot **out_slot);

#endif
