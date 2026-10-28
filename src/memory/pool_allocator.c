#include "memory/pool_allocator.h"
#include <string.h>
#include "core/core_defs.h"
#include "memory/memory_defs.h"

static void rebuild_pool_free_list(PoolAllocator *pool)
{
    size_t slot_index = INDEX_FIRST;

    memset(pool->occupancy_flags, MEMORY_POOL_SLOT_FREE, pool->slot_capacity);
    for (slot_index = INDEX_FIRST; slot_index < pool->slot_capacity; slot_index += INDEX_STEP) {
        pool->free_stack[slot_index] = (pool->slot_capacity - SIZE_ONE) - slot_index;
    }
    pool->free_top_count = pool->slot_capacity;
}

static EngineResult pool_allocate_aligned(
    void *allocator_state,
    size_t size_bytes,
    size_t alignment_bytes,
    void **out_memory)
{
    PoolAllocator *pool = (PoolAllocator *)allocator_state;
    size_t slot_index = SIZE_ZERO;

    if (pool == NULL || pool->slots_buffer == NULL || out_memory == NULL || size_bytes == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_memory = NULL;

    if (!memory_is_valid_alignment(alignment_bytes) || alignment_bytes > pool->slot_alignment_bytes) {
        return ENGINE_RESULT_ERR_INVALID_ALIGNMENT;
    }
    if (size_bytes > pool->slot_stride_bytes) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    if (pool->free_top_count == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_OUT_OF_MEMORY;
    }

    pool->free_top_count -= SIZE_ONE;
    slot_index = pool->free_stack[pool->free_top_count];
    pool->occupancy_flags[slot_index] = MEMORY_POOL_SLOT_OCCUPIED;
    *out_memory = pool->slots_buffer + (slot_index * pool->slot_stride_bytes);
    return ENGINE_RESULT_OK;
}

static EngineResult pool_free_aligned(
    void *allocator_state,
    void *existing_memory,
    size_t size_bytes)
{
    PoolAllocator *pool = (PoolAllocator *)allocator_state;
    uintptr_t base_addr = (uintptr_t)SIZE_ZERO;
    uintptr_t end_addr = (uintptr_t)SIZE_ZERO;
    uintptr_t ptr_addr = (uintptr_t)existing_memory;
    size_t byte_offset = SIZE_ZERO;
    size_t slot_index = SIZE_ZERO;

    if (pool == NULL ||
        pool->slots_buffer == NULL ||
        existing_memory == NULL ||
        size_bytes == SIZE_ZERO ||
        size_bytes > pool->slot_stride_bytes) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    base_addr = (uintptr_t)pool->slots_buffer;
    end_addr = base_addr + (uintptr_t)pool->total_slots_bytes;
    if (ptr_addr < base_addr || ptr_addr >= end_addr) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    byte_offset = (size_t)(ptr_addr - base_addr);
    if ((byte_offset % pool->slot_stride_bytes) != SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ALIGNMENT;
    }

    slot_index = byte_offset / pool->slot_stride_bytes;
    if (pool->occupancy_flags[slot_index] != MEMORY_POOL_SLOT_OCCUPIED) {
        return ENGINE_RESULT_ERR_CORRUPT_STATE;
    }

    pool->occupancy_flags[slot_index] = MEMORY_POOL_SLOT_FREE;
    pool->free_stack[pool->free_top_count] = slot_index;
    pool->free_top_count += SIZE_ONE;
    return ENGINE_RESULT_OK;
}

static EngineResult pool_reallocate_unsupported(
    void *allocator_state,
    void *existing_memory,
    size_t old_size_bytes,
    size_t new_size_bytes,
    size_t alignment_bytes,
    void **out_memory)
{
    (void)allocator_state;
    (void)existing_memory;
    (void)old_size_bytes;
    (void)new_size_bytes;
    (void)alignment_bytes;
    if (out_memory != NULL) {
        *out_memory = NULL;
    }
    return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult pool_reset_vtable(void *allocator_state)
{
    return pool_allocator_reset((PoolAllocator *)allocator_state);
}

static const AllocatorVTable k_pool_vtable = {
    pool_allocate_aligned,
    pool_reallocate_unsupported,
    pool_free_aligned,
    pool_reset_vtable
};

EngineResult pool_allocator_create(
    Allocator *backing_allocator,
    const PoolAllocatorConfig *config,
    PoolAllocator *out_pool)
{
    size_t stride_bytes = SIZE_ZERO;
    size_t slots_bytes = SIZE_ZERO;
    size_t stack_bytes = SIZE_ZERO;
    EngineResult status = ENGINE_RESULT_OK;

    if (backing_allocator == NULL || config == NULL || out_pool == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_pool = (PoolAllocator)CORE_ZERO_INIT;

    if (config->slot_payload_bytes == SIZE_ZERO || config->slot_capacity == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    status = memory_align_up_checked(
        config->slot_payload_bytes,
        config->slot_alignment_bytes,
        &stride_bytes);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }

    status = memory_multiply_size_checked(config->slot_capacity, stride_bytes, &slots_bytes);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    status = memory_multiply_size_checked(config->slot_capacity, sizeof(size_t), &stack_bytes);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }

    status = allocator_alloc(
        backing_allocator,
        slots_bytes,
        config->slot_alignment_bytes,
        (void **)&out_pool->slots_buffer);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }

    status = allocator_alloc(
        backing_allocator,
        stack_bytes,
        MEMORY_PTR_ALIGNMENT_BYTES,
        (void **)&out_pool->free_stack);
    if (status != ENGINE_RESULT_OK) {
        EngineResult cleanup_s1 = allocator_free(backing_allocator, out_pool->slots_buffer, slots_bytes);
        (void)cleanup_s1;
        *out_pool = (PoolAllocator)CORE_ZERO_INIT;
        return status;
    }

    status = allocator_alloc(
        backing_allocator,
        config->slot_capacity,
        MEMORY_MIN_ALIGNMENT_BYTES,
        (void **)&out_pool->occupancy_flags);
    if (status != ENGINE_RESULT_OK) {
        EngineResult cleanup_s2 = allocator_free(backing_allocator, out_pool->free_stack, stack_bytes);
        EngineResult cleanup_s3 = allocator_free(backing_allocator, out_pool->slots_buffer, slots_bytes);
        (void)cleanup_s2;
        (void)cleanup_s3;
        *out_pool = (PoolAllocator)CORE_ZERO_INIT;
        return status;
    }

    out_pool->backing_allocator = backing_allocator;
    out_pool->slot_stride_bytes = stride_bytes;
    out_pool->slot_alignment_bytes = config->slot_alignment_bytes;
    out_pool->slot_capacity = config->slot_capacity;
    out_pool->total_slots_bytes = slots_bytes;
    out_pool->free_stack_bytes = stack_bytes;
    out_pool->allocator_interface.vtable = &k_pool_vtable;
    out_pool->allocator_interface.allocator_state = out_pool;
    rebuild_pool_free_list(out_pool);
    return ENGINE_RESULT_OK;
}

EngineResult pool_allocator_destroy(PoolAllocator *pool)
{
    EngineResult status_flags = ENGINE_RESULT_OK;
    EngineResult status_stack = ENGINE_RESULT_OK;
    EngineResult status_slots = ENGINE_RESULT_OK;

    if (pool == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    if (pool->backing_allocator != NULL) {
        if (pool->occupancy_flags != NULL) {
            status_flags = allocator_free(pool->backing_allocator, pool->occupancy_flags, pool->slot_capacity);
        }
        if (pool->free_stack != NULL) {
            status_stack = allocator_free(pool->backing_allocator, pool->free_stack, pool->free_stack_bytes);
        }
        if (pool->slots_buffer != NULL) {
            status_slots = allocator_free(pool->backing_allocator, pool->slots_buffer, pool->total_slots_bytes);
        }
    }

    *pool = (PoolAllocator)CORE_ZERO_INIT;
    if (status_flags != ENGINE_RESULT_OK) {
        return status_flags;
    }
    if (status_stack != ENGINE_RESULT_OK) {
        return status_stack;
    }
    return status_slots;
}

Allocator *pool_allocator_as_allocator(PoolAllocator *pool)
{
    if (pool == NULL || pool->slots_buffer == NULL) {
        return NULL;
    }
    pool->allocator_interface.allocator_state = pool;
    return &pool->allocator_interface;
}

EngineResult pool_allocator_reset(PoolAllocator *pool)
{
    if (pool == NULL || pool->slots_buffer == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    rebuild_pool_free_list(pool);
    return ENGINE_RESULT_OK;
}

size_t pool_allocator_used_slots(const PoolAllocator *pool)
{
    if (pool == NULL || pool->free_top_count > pool->slot_capacity) {
        return SIZE_ZERO;
    }
    return pool->slot_capacity - pool->free_top_count;
}

size_t pool_allocator_available_slots(const PoolAllocator *pool)
{
    if (pool == NULL) {
        return SIZE_ZERO;
    }
    return pool->free_top_count;
}
