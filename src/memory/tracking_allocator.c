#include "memory/tracking_allocator.h"
#include <string.h>
#include "core/core_defs.h"
#include "memory/memory_defs.h"

typedef struct TrackingBlockHeader {
    void *backing_base;
    size_t user_size_bytes;
    size_t backing_total_bytes;
    uint64_t live_canary;
} TrackingBlockHeader;

static EngineResult tracking_allocate_aligned(
    void *allocator_state,
    size_t size_bytes,
    size_t alignment_bytes,
    void **out_memory)
{
    TrackingAllocator *tracker = (TrackingAllocator *)allocator_state;
    size_t effective_align = SIZE_ZERO;
    size_t overhead_bytes = SIZE_ZERO;
    size_t total_backing_bytes = SIZE_ZERO;
    void *backing_base = NULL;
    uintptr_t min_user_addr = (uintptr_t)SIZE_ZERO;
    uintptr_t mask = (uintptr_t)SIZE_ZERO;
    uintptr_t aligned_user_addr = (uintptr_t)SIZE_ZERO;
    TrackingBlockHeader header = {0};
    EngineResult status = ENGINE_RESULT_OK;

    if (tracker == NULL || tracker->backing_allocator == NULL || out_memory == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_memory = NULL;

    effective_align = (alignment_bytes < MEMORY_PTR_ALIGNMENT_BYTES)
                          ? MEMORY_PTR_ALIGNMENT_BYTES
                          : alignment_bytes;

    status = memory_add_size_checked(sizeof(TrackingBlockHeader), effective_align, &overhead_bytes);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    status = memory_add_size_checked(overhead_bytes, size_bytes, &total_backing_bytes);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }

    status = allocator_alloc(
        tracker->backing_allocator,
        total_backing_bytes,
        effective_align,
        &backing_base);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }

    min_user_addr = (uintptr_t)backing_base + (uintptr_t)sizeof(TrackingBlockHeader);
    mask = (uintptr_t)(effective_align - SIZE_ONE);
    aligned_user_addr = (min_user_addr + mask) & (~mask);

    if ((aligned_user_addr & (uintptr_t)(alignment_bytes - SIZE_ONE)) != (uintptr_t)SIZE_ZERO) {
        EngineResult cleanup_status = allocator_free(tracker->backing_allocator, backing_base, total_backing_bytes);
        (void)cleanup_status;
        tracker->stats.alignment_violation_count += U32_ONE;
        return ENGINE_RESULT_ERR_INVALID_ALIGNMENT;
    }

    header.backing_base = backing_base;
    header.user_size_bytes = size_bytes;
    header.backing_total_bytes = total_backing_bytes;
    header.live_canary = MEMORY_TRACKING_LIVE_CANARY;
    memcpy((uint8_t *)aligned_user_addr - sizeof(TrackingBlockHeader), &header, sizeof(header));

    tracker->stats.total_alloc_calls += U64_ONE;
    tracker->stats.active_allocation_count += U64_ONE;
    tracker->stats.active_allocated_bytes += size_bytes;
    if (tracker->stats.active_allocated_bytes > tracker->stats.peak_allocated_bytes) {
        tracker->stats.peak_allocated_bytes = tracker->stats.active_allocated_bytes;
    }

    *out_memory = (void *)aligned_user_addr;
    return ENGINE_RESULT_OK;
}

static EngineResult tracking_free_aligned(
    void *allocator_state,
    void *existing_memory,
    size_t size_bytes)
{
    TrackingAllocator *tracker = (TrackingAllocator *)allocator_state;
    uint8_t *header_ptr = NULL;
    TrackingBlockHeader header = {0};
    EngineResult status = ENGINE_RESULT_OK;

    if (tracker == NULL || tracker->backing_allocator == NULL || existing_memory == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    header_ptr = (uint8_t *)existing_memory - sizeof(TrackingBlockHeader);
    memcpy(&header, header_ptr, sizeof(header));

    if (header.live_canary != MEMORY_TRACKING_LIVE_CANARY ||
        header.user_size_bytes != size_bytes ||
        tracker->stats.active_allocation_count == U64_ZERO ||
        tracker->stats.active_allocated_bytes < size_bytes) {
        tracker->stats.invalid_free_count += U32_ONE;
        return ENGINE_RESULT_ERR_CORRUPT_STATE;
    }

    header.live_canary = MEMORY_TRACKING_DEAD_CANARY;
    memcpy(header_ptr, &header, sizeof(header));

    status = allocator_free(
        tracker->backing_allocator,
        header.backing_base,
        header.backing_total_bytes);
    if (status != ENGINE_RESULT_OK) {
        tracker->stats.invalid_free_count += U32_ONE;
        return status;
    }

    tracker->stats.total_free_calls += U64_ONE;
    tracker->stats.active_allocation_count -= U64_ONE;
    tracker->stats.active_allocated_bytes -= size_bytes;
    return ENGINE_RESULT_OK;
}

static EngineResult tracking_reallocate_aligned(
    void *allocator_state,
    void *existing_memory,
    size_t old_size_bytes,
    size_t new_size_bytes,
    size_t alignment_bytes,
    void **out_memory)
{
    TrackingAllocator *tracker = (TrackingAllocator *)allocator_state;
    void *new_block = NULL;
    size_t copy_bytes = SIZE_ZERO;
    EngineResult status = ENGINE_RESULT_OK;

    if (tracker == NULL || out_memory == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_memory = NULL;

    status = tracking_allocate_aligned(allocator_state, new_size_bytes, alignment_bytes, &new_block);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }

    copy_bytes = (old_size_bytes < new_size_bytes) ? old_size_bytes : new_size_bytes;
    memcpy(new_block, existing_memory, copy_bytes);

    status = tracking_free_aligned(allocator_state, existing_memory, old_size_bytes);
    if (status != ENGINE_RESULT_OK) {
        (void)tracking_free_aligned(allocator_state, new_block, new_size_bytes);
        return status;
    }

    tracker->stats.total_realloc_calls += U64_ONE;
    *out_memory = new_block;
    return ENGINE_RESULT_OK;
}

static EngineResult tracking_reset_all(void *allocator_state)
{
    TrackingAllocator *tracker = (TrackingAllocator *)allocator_state;
    EngineResult status = ENGINE_RESULT_OK;

    if (tracker == NULL || tracker->backing_allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    status = allocator_reset(tracker->backing_allocator);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }

    tracker->stats.active_allocation_count = U64_ZERO;
    tracker->stats.active_allocated_bytes = SIZE_ZERO;
    return ENGINE_RESULT_OK;
}

static const AllocatorVTable k_tracking_vtable = {
    tracking_allocate_aligned,
    tracking_reallocate_aligned,
    tracking_free_aligned,
    tracking_reset_all
};

EngineResult tracking_allocator_init(
    TrackingAllocator *tracker,
    Allocator *backing_allocator,
    Allocator **out_allocator)
{
    if (tracker == NULL || backing_allocator == NULL || out_allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    *tracker = (TrackingAllocator)CORE_ZERO_INIT;
    tracker->backing_allocator = backing_allocator;
    tracker->allocator_interface.vtable = &k_tracking_vtable;
    tracker->allocator_interface.allocator_state = tracker;
    *out_allocator = &tracker->allocator_interface;
    return ENGINE_RESULT_OK;
}

void tracking_allocator_get_stats(
    const TrackingAllocator *tracker,
    TrackingAllocatorStats *out_stats)
{
    if (out_stats == NULL) {
        return;
    }
    if (tracker == NULL) {
        *out_stats = (TrackingAllocatorStats)CORE_ZERO_INIT;
        return;
    }
    *out_stats = tracker->stats;
}

size_t tracking_allocator_active_bytes(const TrackingAllocator *tracker)
{
    if (tracker == NULL) {
        return SIZE_ZERO;
    }
    return tracker->stats.active_allocated_bytes;
}

uint64_t tracking_allocator_active_count(const TrackingAllocator *tracker)
{
    if (tracker == NULL) {
        return U64_ZERO;
    }
    return tracker->stats.active_allocation_count;
}

uint64_t tracking_allocator_total_alloc_calls(const TrackingAllocator *tracker)
{
    if (tracker == NULL) {
        return U64_ZERO;
    }
    return tracker->stats.total_alloc_calls;
}
