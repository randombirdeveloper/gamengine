#include "gameplay/inventory_system.h"
#include <string.h>

EngineResult inventory_init(
    InventoryContainer *inv,
    Allocator *allocator,
    uint32_t capacity,
    float max_weight)
{
    if (inv == NULL || allocator == NULL || capacity == GAMEPLAY_U32_ZERO || capacity > GAMEPLAY_INVENTORY_CAPACITY_MAX) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(inv, (int)GAMEPLAY_U32_ZERO, sizeof(InventoryContainer));
    inv->allocator = allocator;
    inv->capacity = capacity;
    inv->max_weight = max_weight;
    inv->current_weight = GAMEPLAY_F32_ZERO;
    return ENGINE_RESULT_OK;
}

EngineResult inventory_cleanup(
    InventoryContainer *inv)
{
    if (inv == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(inv, (int)GAMEPLAY_U32_ZERO, sizeof(InventoryContainer));
    return ENGINE_RESULT_OK;
}

EngineResult inventory_add_item(
    InventoryContainer *inv,
    const InventoryItem *item,
    uint32_t *out_slot_idx)
{
    if (inv == NULL || item == NULL || item->count == GAMEPLAY_U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float item_weight_total = item->weight * (float)item->count;
    if (inv->max_weight > GAMEPLAY_F32_ZERO && inv->current_weight + item_weight_total > inv->max_weight) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }

    if (item->max_stack > GAMEPLAY_U32_ONE) {
        for (uint32_t i = GAMEPLAY_U32_ZERO; i < inv->capacity; ++i) {
            InventorySlot *slot = &inv->slots[i];
            if (slot->is_occupied && slot->item.id == item->id && slot->item.count < slot->item.max_stack) {
                uint32_t space = slot->item.max_stack - slot->item.count;
                if (item->count <= space) {
                    slot->item.count += item->count;
                    inv->current_weight += item_weight_total;
                    if (out_slot_idx != NULL) {
                        *out_slot_idx = i;
                    }
                    return ENGINE_RESULT_OK;
                }
            }
        }
    }

    for (uint32_t i = GAMEPLAY_U32_ZERO; i < inv->capacity; ++i) {
        InventorySlot *slot = &inv->slots[i];
        if (!slot->is_occupied) {
            slot->item = *item;
            slot->is_occupied = true;
            inv->current_weight += item_weight_total;
            if (out_slot_idx != NULL) {
                *out_slot_idx = i;
            }
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
}

EngineResult inventory_remove_item(
    InventoryContainer *inv,
    uint32_t slot_idx,
    uint32_t count)
{
    if (inv == NULL || slot_idx >= inv->capacity || count == GAMEPLAY_U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    InventorySlot *slot = &inv->slots[slot_idx];
    if (!slot->is_occupied || slot->item.count < count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float removed_weight = slot->item.weight * (float)count;
    slot->item.count -= count;
    inv->current_weight -= removed_weight;
    if (inv->current_weight < GAMEPLAY_F32_ZERO) {
        inv->current_weight = GAMEPLAY_F32_ZERO;
    }
    if (slot->item.count == GAMEPLAY_U32_ZERO) {
        slot->is_occupied = false;
        memset(&slot->item, (int)GAMEPLAY_U32_ZERO, sizeof(InventoryItem));
    }
    return ENGINE_RESULT_OK;
}

EngineResult inventory_split_stack(
    InventoryContainer *inv,
    uint32_t from_slot,
    uint32_t to_slot,
    uint32_t count)
{
    if (inv == NULL || from_slot >= inv->capacity || to_slot >= inv->capacity || from_slot == to_slot || count == GAMEPLAY_U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    InventorySlot *src = &inv->slots[from_slot];
    InventorySlot *dst = &inv->slots[to_slot];
    if (!src->is_occupied || dst->is_occupied || src->item.count <= count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    dst->item = src->item;
    dst->item.count = count;
    dst->is_occupied = true;
    src->item.count -= count;
    return ENGINE_RESULT_OK;
}

EngineResult inventory_swap_slots(
    InventoryContainer *inv,
    uint32_t slot_a,
    uint32_t slot_b)
{
    if (inv == NULL || slot_a >= inv->capacity || slot_b >= inv->capacity) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (slot_a == slot_b) {
        return ENGINE_RESULT_OK;
    }
    InventorySlot temp = inv->slots[slot_a];
    inv->slots[slot_a] = inv->slots[slot_b];
    inv->slots[slot_b] = temp;
    return ENGINE_RESULT_OK;
}

EngineResult inventory_find_item_by_id(
    const InventoryContainer *inv,
    uint32_t item_id,
    uint32_t *out_slot_idx)
{
    if (inv == NULL || out_slot_idx == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = GAMEPLAY_U32_ZERO; i < inv->capacity; ++i) {
        if (inv->slots[i].is_occupied && inv->slots[i].item.id == item_id) {
            *out_slot_idx = i;
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

EngineResult inventory_get_slot(
    const InventoryContainer *inv,
    uint32_t slot_idx,
    const InventorySlot **out_slot)
{
    if (inv == NULL || slot_idx >= inv->capacity || out_slot == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_slot = &inv->slots[slot_idx];
    return ENGINE_RESULT_OK;
}
