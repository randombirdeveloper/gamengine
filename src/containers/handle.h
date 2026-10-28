#ifndef CONTAINERS_HANDLE_H
#define CONTAINERS_HANDLE_H

#include <stdbool.h>
#include <stdint.h>

typedef struct ResourceHandle {
    uint32_t slot_index;
    uint16_t generation;
    uint16_t resource_type_id;
} ResourceHandle;

typedef ResourceHandle Handle;

ResourceHandle resource_handle_make(
    uint32_t slot_index,
    uint16_t generation,
    uint16_t resource_type_id);

ResourceHandle resource_handle_make_invalid(uint16_t resource_type_id);

bool resource_handle_is_valid(ResourceHandle handle, uint16_t expected_type_id);

bool resource_handle_equals(ResourceHandle left_handle, ResourceHandle right_handle);

uint16_t resource_handle_next_generation(uint16_t current_generation);

uint64_t resource_handle_pack_u64(ResourceHandle handle);

ResourceHandle resource_handle_unpack_u64(uint64_t packed_value);

#endif
