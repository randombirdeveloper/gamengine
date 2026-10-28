#ifndef MEMORY_TRACKING_ALLOCATOR_H
#define MEMORY_TRACKING_ALLOCATOR_H

#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"

typedef struct TrackingAllocatorStats {
    uint64_t total_alloc_calls;
    uint64_t total_free_calls;
    uint64_t total_realloc_calls;
    uint64_t active_allocation_count;
    size_t active_allocated_bytes;
    size_t peak_allocated_bytes;
    uint32_t invalid_free_count;
    uint32_t alignment_violation_count;
} TrackingAllocatorStats;

typedef struct TrackingAllocator {
    Allocator allocator_interface;
    Allocator *backing_allocator;
    TrackingAllocatorStats stats;
} TrackingAllocator;

ENGINE_NODISCARD EngineResult tracking_allocator_init(
    TrackingAllocator *tracker,
    Allocator *backing_allocator,
    Allocator **out_allocator);

void tracking_allocator_get_stats(
    const TrackingAllocator *tracker,
    TrackingAllocatorStats *out_stats);

size_t tracking_allocator_active_bytes(const TrackingAllocator *tracker);

uint64_t tracking_allocator_active_count(const TrackingAllocator *tracker);

uint64_t tracking_allocator_total_alloc_calls(const TrackingAllocator *tracker);

#endif
