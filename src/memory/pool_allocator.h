#ifndef MEMORY_POOL_ALLOCATOR_H
#define MEMORY_POOL_ALLOCATOR_H

#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"

typedef struct PoolAllocatorConfig {
    size_t slot_payload_bytes;
    size_t slot_alignment_bytes;
    size_t slot_capacity;
} PoolAllocatorConfig;

typedef struct PoolAllocator {
    Allocator allocator_interface;
    Allocator *backing_allocator;
    uint8_t *slots_buffer;
    size_t *free_stack;
    uint8_t *occupancy_flags;
    size_t slot_stride_bytes;
    size_t slot_alignment_bytes;
    size_t slot_capacity;
    size_t total_slots_bytes;
    size_t free_stack_bytes;
    size_t free_top_count;
} PoolAllocator;

ENGINE_NODISCARD EngineResult pool_allocator_create(
    Allocator *backing_allocator,
    const PoolAllocatorConfig *config,
    PoolAllocator *out_pool);

ENGINE_NODISCARD EngineResult pool_allocator_destroy(PoolAllocator *pool);

Allocator *pool_allocator_as_allocator(PoolAllocator *pool);

ENGINE_NODISCARD EngineResult pool_allocator_reset(PoolAllocator *pool);

size_t pool_allocator_used_slots(const PoolAllocator *pool);

size_t pool_allocator_available_slots(const PoolAllocator *pool);

#endif
