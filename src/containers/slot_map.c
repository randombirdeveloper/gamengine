#include "containers/slot_map.h"
#include "containers/handle_defs.h"
#include "containers/slot_map_defs.h"
#include "core/core_defs.h"
#include "memory/memory_defs.h"

typedef struct SlotMapSparseEntry {
    uint32_t dense_index;
    uint16_t generation;
    uint8_t is_alive;
} SlotMapSparseEntry;

static EngineResult validate_live_slot(
    const SlotMap *slot_map,
    ResourceHandle handle,
    const SlotMapSparseEntry **out_entry)
{
    const SlotMapSparseEntry *entry = NULL;
    if (slot_map == NULL || out_entry == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_entry = NULL;
    if (!resource_handle_is_valid(handle, slot_map->resource_type_id)) {
        return ENGINE_RESULT_ERR_STALE_HANDLE;
    }
    entry = (const SlotMapSparseEntry *)dense_array_get_const(&slot_map->sparse_slots, (size_t)handle.slot_index);
    if (entry == NULL || entry->is_alive == BYTE_ZERO || entry->generation != handle.generation) {
        return ENGINE_RESULT_ERR_STALE_HANDLE;
    }
    *out_entry = entry;
    return ENGINE_RESULT_OK;
}

EngineResult slot_map_create(Allocator *allocator, const SlotMapConfig *config, SlotMap *out_slot_map)
{
    DenseArrayConfig sparse_cfg = {0};
    DenseArrayConfig u32_cfg = {0};
    DenseArrayConfig payload_cfg = {0};
    EngineResult status = ENGINE_RESULT_OK;

    if (allocator == NULL || config == NULL || out_slot_map == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_slot_map = (SlotMap)CORE_ZERO_INIT;
    if (config->payload_stride_bytes == SIZE_ZERO || config->resource_type_id == HANDLE_TYPE_NONE) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    sparse_cfg.element_stride_bytes = sizeof(SlotMapSparseEntry);
    sparse_cfg.element_alignment_bytes = MEMORY_PTR_ALIGNMENT_BYTES;
    sparse_cfg.initial_capacity = config->initial_capacity;
    u32_cfg.element_stride_bytes = sizeof(uint32_t);
    u32_cfg.element_alignment_bytes = sizeof(uint32_t);
    u32_cfg.initial_capacity = config->initial_capacity;
    payload_cfg.element_stride_bytes = config->payload_stride_bytes;
    payload_cfg.element_alignment_bytes = config->payload_alignment_bytes;
    payload_cfg.initial_capacity = config->initial_capacity;

    status = dense_array_create(allocator, &sparse_cfg, &out_slot_map->sparse_slots);
    if (status == ENGINE_RESULT_OK) {
        status = dense_array_create(allocator, &u32_cfg, &out_slot_map->free_slot_indices);
    }
    if (status == ENGINE_RESULT_OK) {
        status = dense_array_create(allocator, &payload_cfg, &out_slot_map->dense_payloads);
    }
    if (status == ENGINE_RESULT_OK) {
        status = dense_array_create(allocator, &u32_cfg, &out_slot_map->dense_to_sparse);
    }
    if (status != ENGINE_RESULT_OK) {
        EngineResult cleanup_status = slot_map_destroy(out_slot_map);
        (void)cleanup_status;
        return status;
    }
    out_slot_map->resource_type_id = config->resource_type_id;
    return ENGINE_RESULT_OK;
}

EngineResult slot_map_destroy(SlotMap *slot_map)
{
    EngineResult s1 = ENGINE_RESULT_OK;
    EngineResult s2 = ENGINE_RESULT_OK;
    EngineResult s3 = ENGINE_RESULT_OK;
    EngineResult s4 = ENGINE_RESULT_OK;
    if (slot_map == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    s1 = dense_array_destroy(&slot_map->dense_to_sparse);
    s2 = dense_array_destroy(&slot_map->dense_payloads);
    s3 = dense_array_destroy(&slot_map->free_slot_indices);
    s4 = dense_array_destroy(&slot_map->sparse_slots);
    *slot_map = (SlotMap)CORE_ZERO_INIT;
    if (s1 != ENGINE_RESULT_OK) {
        return s1;
    }
    if (s2 != ENGINE_RESULT_OK) {
        return s2;
    }
    return (s3 != ENGINE_RESULT_OK) ? s3 : s4;
}

void slot_map_clear(SlotMap *slot_map)
{
    size_t sparse_count = SIZE_ZERO;
    size_t idx = INDEX_FIRST;
    if (slot_map == NULL) {
        return;
    }
    dense_array_clear(&slot_map->dense_payloads);
    dense_array_clear(&slot_map->dense_to_sparse);
    dense_array_clear(&slot_map->free_slot_indices);
    sparse_count = dense_array_count(&slot_map->sparse_slots);
    for (idx = INDEX_FIRST; idx < sparse_count; idx += INDEX_STEP) {
        uint32_t rev_idx = (uint32_t)((sparse_count - SIZE_ONE) - idx);
        SlotMapSparseEntry *entry = (SlotMapSparseEntry *)dense_array_get_mutable(&slot_map->sparse_slots, (size_t)rev_idx);
        if (entry != NULL) {
            EngineResult push_status = ENGINE_RESULT_OK;
            if (entry->is_alive != BYTE_ZERO) {
                entry->generation = resource_handle_next_generation(entry->generation);
                entry->is_alive = BYTE_ZERO;
            }
            push_status = dense_array_push_back(&slot_map->free_slot_indices, &rev_idx, NULL);
            (void)push_status;
        }
    }
}

EngineResult slot_map_insert(SlotMap *slot_map, const void *payload_data, ResourceHandle *out_handle)
{
    size_t next_dense_count = SIZE_ZERO;
    uint32_t chosen_sparse_idx = U32_ZERO;
    uint16_t chosen_generation = HANDLE_INITIAL_GENERATION;
    EngineResult status = ENGINE_RESULT_OK;

    if (slot_map == NULL || payload_data == NULL || out_handle == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_handle = resource_handle_make_invalid(slot_map->resource_type_id);
    next_dense_count = dense_array_count(&slot_map->dense_payloads) + SIZE_ONE;
    if (next_dense_count >= SLOT_MAP_MAX_SLOTS) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    status = dense_array_reserve(&slot_map->dense_payloads, next_dense_count);
    if (status == ENGINE_RESULT_OK) {
        status = dense_array_reserve(&slot_map->dense_to_sparse, next_dense_count);
    }
    if (status != ENGINE_RESULT_OK) {
        return status;
    }

    if (dense_array_count(&slot_map->free_slot_indices) > SIZE_ZERO) {
        SlotMapSparseEntry *reused = NULL;
        status = dense_array_pop_back(&slot_map->free_slot_indices, &chosen_sparse_idx);
        if (status != ENGINE_RESULT_OK) {
            return status;
        }
        reused = (SlotMapSparseEntry *)dense_array_get_mutable(&slot_map->sparse_slots, (size_t)chosen_sparse_idx);
        reused->dense_index = (uint32_t)(next_dense_count - SIZE_ONE);
        reused->is_alive = BYTE_ONE;
        chosen_generation = reused->generation;
    } else {
        SlotMapSparseEntry fresh = {0};
        size_t inserted_sparse = SIZE_ZERO;
        status = dense_array_reserve(&slot_map->free_slot_indices, dense_array_count(&slot_map->sparse_slots) + SIZE_ONE);
        if (status != ENGINE_RESULT_OK) {
            return status;
        }
        fresh.dense_index = (uint32_t)(next_dense_count - SIZE_ONE);
        fresh.generation = HANDLE_INITIAL_GENERATION;
        fresh.is_alive = BYTE_ONE;
        status = dense_array_push_back(&slot_map->sparse_slots, &fresh, &inserted_sparse);
        if (status != ENGINE_RESULT_OK) {
            return status;
        }
        chosen_sparse_idx = (uint32_t)inserted_sparse;
        chosen_generation = fresh.generation;
    }

    status = dense_array_push_back(&slot_map->dense_payloads, payload_data, NULL);
    if (status == ENGINE_RESULT_OK) {
        status = dense_array_push_back(&slot_map->dense_to_sparse, &chosen_sparse_idx, NULL);
    }
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    *out_handle = resource_handle_make(chosen_sparse_idx, chosen_generation, slot_map->resource_type_id);
    return ENGINE_RESULT_OK;
}

EngineResult slot_map_remove(SlotMap *slot_map, ResourceHandle handle, void *out_removed_payload)
{
    const SlotMapSparseEntry *const_entry = NULL;
    SlotMapSparseEntry *mutable_entry = NULL;
    size_t removed_dense_idx = SIZE_ZERO;
    size_t last_dense_idx = SIZE_ZERO;
    uint32_t sparse_idx = handle.slot_index;
    EngineResult status = validate_live_slot(slot_map, handle, &const_entry);

    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    mutable_entry = (SlotMapSparseEntry *)dense_array_get_mutable(&slot_map->sparse_slots, (size_t)sparse_idx);
    removed_dense_idx = (size_t)mutable_entry->dense_index;
    last_dense_idx = dense_array_count(&slot_map->dense_payloads) - SIZE_ONE;
    mutable_entry->is_alive = BYTE_ZERO;
    mutable_entry->generation = resource_handle_next_generation(mutable_entry->generation);
    status = dense_array_swap_remove(&slot_map->dense_payloads, removed_dense_idx, out_removed_payload);
    if (status == ENGINE_RESULT_OK) {
        status = dense_array_swap_remove(&slot_map->dense_to_sparse, removed_dense_idx, NULL);
    }
    if (status != ENGINE_RESULT_OK) {
        return status;
    }

    if (removed_dense_idx < last_dense_idx) {
        const uint32_t *moved_sparse_ptr = (const uint32_t *)dense_array_get_const(&slot_map->dense_to_sparse, removed_dense_idx);
        SlotMapSparseEntry *moved_entry = (SlotMapSparseEntry *)dense_array_get_mutable(&slot_map->sparse_slots, (size_t)(*moved_sparse_ptr));
        moved_entry->dense_index = (uint32_t)removed_dense_idx;
    }
    return dense_array_push_back(&slot_map->free_slot_indices, &sparse_idx, NULL);
}

EngineResult slot_map_resolve_mutable(SlotMap *slot_map, ResourceHandle handle, void **out_payload_ptr)
{
    const SlotMapSparseEntry *entry = NULL;
    EngineResult status = ENGINE_RESULT_OK;
    if (out_payload_ptr == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_payload_ptr = NULL;
    status = validate_live_slot(slot_map, handle, &entry);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    *out_payload_ptr = dense_array_get_mutable(&slot_map->dense_payloads, (size_t)entry->dense_index);
    return ENGINE_RESULT_OK;
}

EngineResult slot_map_resolve_const(const SlotMap *slot_map, ResourceHandle handle, const void **out_payload_ptr)
{
    const SlotMapSparseEntry *entry = NULL;
    EngineResult status = ENGINE_RESULT_OK;
    if (out_payload_ptr == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_payload_ptr = NULL;
    status = validate_live_slot(slot_map, handle, &entry);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    *out_payload_ptr = dense_array_get_const(&slot_map->dense_payloads, (size_t)entry->dense_index);
    return ENGINE_RESULT_OK;
}

bool slot_map_is_alive(const SlotMap *slot_map, ResourceHandle handle)
{
    const SlotMapSparseEntry *entry = NULL;
    return validate_live_slot(slot_map, handle, &entry) == ENGINE_RESULT_OK;
}

size_t slot_map_active_count(const SlotMap *slot_map)
{
    return (slot_map != NULL) ? dense_array_count(&slot_map->dense_payloads) : SIZE_ZERO;
}

void *slot_map_dense_data_mutable(SlotMap *slot_map)
{
    return (slot_map != NULL) ? dense_array_raw_data(&slot_map->dense_payloads) : NULL;
}

const void *slot_map_dense_data_const(const SlotMap *slot_map)
{
    return (slot_map != NULL) ? dense_array_raw_data_const(&slot_map->dense_payloads) : NULL;
}

EngineResult slot_map_handle_at_dense_index(const SlotMap *slot_map, size_t dense_index, ResourceHandle *out_handle)
{
    const uint32_t *sparse_idx_ptr = NULL;
    const SlotMapSparseEntry *entry = NULL;
    if (slot_map == NULL || out_handle == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_handle = resource_handle_make_invalid(slot_map->resource_type_id);
    sparse_idx_ptr = (const uint32_t *)dense_array_get_const(&slot_map->dense_to_sparse, dense_index);
    if (sparse_idx_ptr == NULL) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    entry = (const SlotMapSparseEntry *)dense_array_get_const(&slot_map->sparse_slots, (size_t)(*sparse_idx_ptr));
    if (entry == NULL || entry->is_alive == BYTE_ZERO) {
        return ENGINE_RESULT_ERR_CORRUPT_STATE;
    }
    *out_handle = resource_handle_make(*sparse_idx_ptr, entry->generation, slot_map->resource_type_id);
    return ENGINE_RESULT_OK;
}
