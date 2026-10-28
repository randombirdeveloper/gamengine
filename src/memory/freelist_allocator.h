#ifndef MEMORY_FREELIST_ALLOCATOR_H
#define MEMORY_FREELIST_ALLOCATOR_H

#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"

typedef struct FreeListAllocator {
    Allocator allocator_interface;
    Allocator *backing_allocator;
    uint8_t *buffer_base;
    size_t capacity_bytes;
    size_t backing_alignment_bytes;
    size_t used_block_bytes;
    size_t active_allocation_count;
} FreeListAllocator;

ENGINE_NODISCARD EngineResult freelist_allocator_create(
    Allocator *backing_allocator,
    size_t capacity_bytes,
    size_t backing_alignment_bytes,
    FreeListAllocator *out_allocator);

ENGINE_NODISCARD EngineResult freelist_allocator_destroy(FreeListAllocator *allocator);

Allocator *freelist_allocator_as_allocator(FreeListAllocator *allocator);

ENGINE_NODISCARD EngineResult freelist_allocator_reset(FreeListAllocator *allocator);

size_t freelist_allocator_free_bytes(const FreeListAllocator *allocator);

size_t freelist_allocator_active_allocations(const FreeListAllocator *allocator);

#endif
