#include "containers/handle.h"
#include "containers/handle_defs.h"
#include "core/core_defs.h"

ResourceHandle resource_handle_make(
    uint32_t slot_index,
    uint16_t generation,
    uint16_t resource_type_id)
{
    ResourceHandle handle = {0};
    handle.slot_index = slot_index;
    handle.generation = generation;
    handle.resource_type_id = resource_type_id;
    return handle;
}

ResourceHandle resource_handle_make_invalid(uint16_t resource_type_id)
{
    return resource_handle_make(
        HANDLE_INVALID_INDEX,
        HANDLE_INVALID_GENERATION,
        resource_type_id);
}

bool resource_handle_is_valid(ResourceHandle handle, uint16_t expected_type_id)
{
    if (expected_type_id == HANDLE_TYPE_NONE) {
        return false;
    }
    return handle.generation != HANDLE_INVALID_GENERATION &&
           handle.resource_type_id == expected_type_id;
}

bool resource_handle_equals(ResourceHandle left_handle, ResourceHandle right_handle)
{
    return left_handle.slot_index == right_handle.slot_index &&
           left_handle.generation == right_handle.generation &&
           left_handle.resource_type_id == right_handle.resource_type_id;
}

uint16_t resource_handle_next_generation(uint16_t current_generation)
{
    if (current_generation == HANDLE_INVALID_GENERATION || current_generation == UINT16_MAX) {
        return HANDLE_INITIAL_GENERATION;
    }
    return (uint16_t)(current_generation + U16_ONE);
}

uint64_t resource_handle_pack_u64(ResourceHandle handle)
{
    uint64_t index_bits = ((uint64_t)handle.slot_index) & HANDLE_PACK_INDEX_MASK;
    uint64_t gen_bits = (((uint64_t)handle.generation) & HANDLE_PACK_U16_MASK) << HANDLE_PACK_GEN_SHIFT;
    uint64_t type_bits = (((uint64_t)handle.resource_type_id) & HANDLE_PACK_U16_MASK) << HANDLE_PACK_TYPE_SHIFT;
    return index_bits | gen_bits | type_bits;
}

ResourceHandle resource_handle_unpack_u64(uint64_t packed_value)
{
    uint32_t slot_index = (uint32_t)(packed_value & HANDLE_PACK_INDEX_MASK);
    uint16_t generation = (uint16_t)((packed_value >> HANDLE_PACK_GEN_SHIFT) & HANDLE_PACK_U16_MASK);
    uint16_t type_id = (uint16_t)((packed_value >> HANDLE_PACK_TYPE_SHIFT) & HANDLE_PACK_U16_MASK);
    return resource_handle_make(slot_index, generation, type_id);
}
