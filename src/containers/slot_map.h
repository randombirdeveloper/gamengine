#ifndef CONTAINERS_SLOT_MAP_H
#define CONTAINERS_SLOT_MAP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "containers/dense_array.h"
#include "containers/handle.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"

typedef struct SlotMapConfig {
    size_t payload_stride_bytes;
    size_t payload_alignment_bytes;
    size_t initial_capacity;
    uint16_t resource_type_id;
} SlotMapConfig;

typedef struct SlotMap {
    DenseArray sparse_slots;
    DenseArray free_slot_indices;
    DenseArray dense_payloads;
    DenseArray dense_to_sparse;
    uint16_t resource_type_id;
} SlotMap;

ENGINE_NODISCARD EngineResult slot_map_create(
    Allocator *allocator,
    const SlotMapConfig *config,
    SlotMap *out_slot_map);

ENGINE_NODISCARD EngineResult slot_map_destroy(SlotMap *slot_map);

void slot_map_clear(SlotMap *slot_map);

ENGINE_NODISCARD EngineResult slot_map_insert(
    SlotMap *slot_map,
    const void *payload_data,
    ResourceHandle *out_handle);

ENGINE_NODISCARD EngineResult slot_map_remove(
    SlotMap *slot_map,
    ResourceHandle handle,
    void *out_removed_payload);

ENGINE_NODISCARD EngineResult slot_map_resolve_mutable(
    SlotMap *slot_map,
    ResourceHandle handle,
    void **out_payload_ptr);

ENGINE_NODISCARD EngineResult slot_map_resolve_const(
    const SlotMap *slot_map,
    ResourceHandle handle,
    const void **out_payload_ptr);

bool slot_map_is_alive(const SlotMap *slot_map, ResourceHandle handle);

size_t slot_map_active_count(const SlotMap *slot_map);

void *slot_map_dense_data_mutable(SlotMap *slot_map);

const void *slot_map_dense_data_const(const SlotMap *slot_map);

ENGINE_NODISCARD EngineResult slot_map_handle_at_dense_index(
    const SlotMap *slot_map,
    size_t dense_index,
    ResourceHandle *out_handle);

#endif
