#include "memory/freelist_allocator.h"
#include <stdbool.h>
#include <string.h>
#include "core/core_defs.h"
#include "memory/memory_defs.h"

typedef struct FreeListBlockNode {
    size_t total_span_bytes;
    uint64_t guard_canary;
    uint8_t is_occupied;
} FreeListBlockNode;

typedef struct FreeListUserFooter {
    size_t block_offset_bytes;
    size_t requested_size_bytes;
    uint64_t guard_canary;
} FreeListUserFooter;

static void write_block_node(uint8_t *base, size_t offset, const FreeListBlockNode *node)
{
    memcpy(base + offset, node, sizeof(FreeListBlockNode));
}

static void read_block_node(const uint8_t *base, size_t offset, FreeListBlockNode *out_node)
{
    memcpy(out_node, base + offset, sizeof(FreeListBlockNode));
}

static size_t minimum_splittable_span_bytes(void)
{
    size_t raw_min = sizeof(FreeListBlockNode) + sizeof(FreeListUserFooter) + MEMORY_FREELIST_MIN_SPLIT_PAYLOAD_BYTES;
    size_t aligned_min = raw_min;
    EngineResult align_status = memory_align_up_checked(raw_min, MEMORY_PTR_ALIGNMENT_BYTES, &aligned_min);
    (void)align_status;
    return aligned_min;
}

static void coalesce_adjacent_free_blocks(FreeListAllocator *fl)
{
    size_t offset = SIZE_ZERO;
    FreeListBlockNode current = {0};
    FreeListBlockNode next_node = {0};
    while (offset < fl->capacity_bytes) {
        read_block_node(fl->buffer_base, offset, &current);
        if (current.total_span_bytes == SIZE_ZERO || (offset + current.total_span_bytes) > fl->capacity_bytes) {
            return;
        }
        if (current.is_occupied == BYTE_ZERO && (offset + current.total_span_bytes) < fl->capacity_bytes) {
            read_block_node(fl->buffer_base, offset + current.total_span_bytes, &next_node);
            if (next_node.guard_canary == MEMORY_FREELIST_GUARD_CANARY && next_node.is_occupied == BYTE_ZERO) {
                current.total_span_bytes += next_node.total_span_bytes;
                write_block_node(fl->buffer_base, offset, &current);
                continue;
            }
        }
        offset += current.total_span_bytes;
    }
}

static bool try_claim_free_block(
    FreeListAllocator *fl, size_t offset, FreeListBlockNode node,
    size_t size_bytes, uintptr_t mask, size_t min_split_bytes, void **out_memory)
{
    uintptr_t base_addr = (uintptr_t)fl->buffer_base;
    uintptr_t block_start = base_addr + (uintptr_t)offset;
    uintptr_t block_end = block_start + (uintptr_t)node.total_span_bytes;
    uintptr_t min_user = block_start + (uintptr_t)sizeof(FreeListBlockNode) + (uintptr_t)sizeof(FreeListUserFooter);
    uintptr_t aligned_user = (uintptr_t)SIZE_ZERO;
    size_t used_end_offset = SIZE_ZERO;
    size_t aligned_split_offset = SIZE_ZERO;
    FreeListUserFooter footer = {0};

    if (min_user > (UINTPTR_MAX - mask)) {
        return false;
    }
    aligned_user = (min_user + mask) & (~mask);
    if (aligned_user >= block_end || size_bytes > (size_t)(block_end - aligned_user)) {
        return false;
    }
    used_end_offset = (size_t)(aligned_user - base_addr) + size_bytes;
    if (memory_align_up_checked(used_end_offset, MEMORY_PTR_ALIGNMENT_BYTES, &aligned_split_offset) == ENGINE_RESULT_OK &&
        aligned_split_offset < (offset + node.total_span_bytes) &&
        ((offset + node.total_span_bytes) - aligned_split_offset) >= min_split_bytes) {
        FreeListBlockNode remainder = {0};
        remainder.total_span_bytes = (offset + node.total_span_bytes) - aligned_split_offset;
        remainder.guard_canary = MEMORY_FREELIST_GUARD_CANARY;
        remainder.is_occupied = BYTE_ZERO;
        write_block_node(fl->buffer_base, aligned_split_offset, &remainder);
        node.total_span_bytes = aligned_split_offset - offset;
    }

    node.is_occupied = BYTE_ONE;
    write_block_node(fl->buffer_base, offset, &node);
    footer.block_offset_bytes = offset;
    footer.requested_size_bytes = size_bytes;
    footer.guard_canary = MEMORY_FREELIST_GUARD_CANARY;
    memcpy((uint8_t *)aligned_user - sizeof(FreeListUserFooter), &footer, sizeof(footer));
    fl->used_block_bytes += node.total_span_bytes;
    fl->active_allocation_count += SIZE_ONE;
    *out_memory = (void *)aligned_user;
    return true;
}

static EngineResult freelist_allocate_aligned(void *state, size_t size_bytes, size_t align, void **out_memory)
{
    FreeListAllocator *fl = (FreeListAllocator *)state;
    size_t offset = SIZE_ZERO;
    uintptr_t mask = (uintptr_t)SIZE_ZERO;
    size_t min_split_bytes = minimum_splittable_span_bytes();

    if (fl == NULL || fl->buffer_base == NULL || out_memory == NULL || size_bytes == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_memory = NULL;
    if (!memory_is_valid_alignment(align)) {
        return ENGINE_RESULT_ERR_INVALID_ALIGNMENT;
    }
    mask = (uintptr_t)(align - SIZE_ONE);
    while (offset < fl->capacity_bytes) {
        FreeListBlockNode node = {0};
        read_block_node(fl->buffer_base, offset, &node);
        if (node.guard_canary != MEMORY_FREELIST_GUARD_CANARY || node.total_span_bytes == SIZE_ZERO) {
            return ENGINE_RESULT_ERR_CORRUPT_STATE;
        }
        if (node.is_occupied == BYTE_ZERO &&
            try_claim_free_block(fl, offset, node, size_bytes, mask, min_split_bytes, out_memory)) {
            return ENGINE_RESULT_OK;
        }
        offset += node.total_span_bytes;
    }
    return ENGINE_RESULT_ERR_OUT_OF_MEMORY;
}

static EngineResult freelist_free_aligned(void *allocator_state, void *existing_memory, size_t size_bytes)
{
    FreeListAllocator *fl = (FreeListAllocator *)allocator_state;
    uintptr_t base_addr = (uintptr_t)SIZE_ZERO;
    uintptr_t user_addr = (uintptr_t)existing_memory;
    FreeListUserFooter footer = {0};
    FreeListBlockNode node = {0};

    if (fl == NULL || fl->buffer_base == NULL || existing_memory == NULL || size_bytes == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    base_addr = (uintptr_t)fl->buffer_base;
    if (user_addr < (base_addr + sizeof(FreeListBlockNode) + sizeof(FreeListUserFooter)) ||
        user_addr >= (base_addr + (uintptr_t)fl->capacity_bytes)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memcpy(&footer, (uint8_t *)user_addr - sizeof(FreeListUserFooter), sizeof(footer));
    if (footer.guard_canary != MEMORY_FREELIST_GUARD_CANARY ||
        footer.requested_size_bytes != size_bytes ||
        footer.block_offset_bytes >= fl->capacity_bytes) {
        return ENGINE_RESULT_ERR_CORRUPT_STATE;
    }
    read_block_node(fl->buffer_base, footer.block_offset_bytes, &node);
    if (node.guard_canary != MEMORY_FREELIST_GUARD_CANARY || node.is_occupied == BYTE_ZERO) {
        return ENGINE_RESULT_ERR_CORRUPT_STATE;
    }
    footer.guard_canary = U64_ZERO;
    memcpy((uint8_t *)user_addr - sizeof(FreeListUserFooter), &footer, sizeof(footer));
    node.is_occupied = BYTE_ZERO;
    write_block_node(fl->buffer_base, footer.block_offset_bytes, &node);
    fl->used_block_bytes -= node.total_span_bytes;
    fl->active_allocation_count -= SIZE_ONE;
    coalesce_adjacent_free_blocks(fl);
    return ENGINE_RESULT_OK;
}

static EngineResult freelist_reallocate_aligned(
    void *state, void *existing_memory, size_t old_size,
    size_t new_size, size_t align, void **out_memory)
{
    void *new_block = NULL;
    size_t copy_bytes = SIZE_ZERO;
    EngineResult status = ENGINE_RESULT_OK;
    if (out_memory == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_memory = NULL;
    status = freelist_allocate_aligned(state, new_size, align, &new_block);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    copy_bytes = (old_size < new_size) ? old_size : new_size;
    memcpy(new_block, existing_memory, copy_bytes);
    status = freelist_free_aligned(state, existing_memory, old_size);
    if (status != ENGINE_RESULT_OK) {
        (void)freelist_free_aligned(state, new_block, new_size);
        return status;
    }
    *out_memory = new_block;
    return ENGINE_RESULT_OK;
}

static EngineResult freelist_reset_vtable(void *allocator_state)
{
    return freelist_allocator_reset((FreeListAllocator *)allocator_state);
}

static const AllocatorVTable k_freelist_vtable = {
    freelist_allocate_aligned,
    freelist_reallocate_aligned,
    freelist_free_aligned,
    freelist_reset_vtable
};

EngineResult freelist_allocator_create(
    Allocator *backing_allocator, size_t capacity_bytes,
    size_t backing_alignment_bytes, FreeListAllocator *out_allocator)
{
    size_t aligned_capacity = SIZE_ZERO;
    size_t effective_align = SIZE_ZERO;
    EngineResult status = ENGINE_RESULT_OK;
    if (backing_allocator == NULL || out_allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_allocator = (FreeListAllocator)CORE_ZERO_INIT;
    if (capacity_bytes < minimum_splittable_span_bytes()) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!memory_is_valid_alignment(backing_alignment_bytes)) {
        return ENGINE_RESULT_ERR_INVALID_ALIGNMENT;
    }
    effective_align = (backing_alignment_bytes < MEMORY_PTR_ALIGNMENT_BYTES)
                          ? MEMORY_PTR_ALIGNMENT_BYTES
                          : backing_alignment_bytes;
    status = memory_align_up_checked(capacity_bytes, MEMORY_PTR_ALIGNMENT_BYTES, &aligned_capacity);
    if (status == ENGINE_RESULT_OK) {
        status = allocator_alloc(backing_allocator, aligned_capacity, effective_align, (void **)&out_allocator->buffer_base);
    }
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    out_allocator->backing_allocator = backing_allocator;
    out_allocator->capacity_bytes = aligned_capacity;
    out_allocator->backing_alignment_bytes = effective_align;
    out_allocator->allocator_interface.vtable = &k_freelist_vtable;
    out_allocator->allocator_interface.allocator_state = out_allocator;
    return freelist_allocator_reset(out_allocator);
}

EngineResult freelist_allocator_destroy(FreeListAllocator *allocator)
{
    if (allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (allocator->backing_allocator != NULL && allocator->buffer_base != NULL) {
        EngineResult status = allocator_free(allocator->backing_allocator, allocator->buffer_base, allocator->capacity_bytes);
        if (status != ENGINE_RESULT_OK) {
            return status;
        }
    }
    *allocator = (FreeListAllocator)CORE_ZERO_INIT;
    return ENGINE_RESULT_OK;
}

Allocator *freelist_allocator_as_allocator(FreeListAllocator *allocator)
{
    if (allocator == NULL || allocator->buffer_base == NULL) {
        return NULL;
    }
    allocator->allocator_interface.allocator_state = allocator;
    return &allocator->allocator_interface;
}

EngineResult freelist_allocator_reset(FreeListAllocator *allocator)
{
    FreeListBlockNode root_node = {0};
    if (allocator == NULL || allocator->buffer_base == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    root_node.total_span_bytes = allocator->capacity_bytes;
    root_node.guard_canary = MEMORY_FREELIST_GUARD_CANARY;
    root_node.is_occupied = BYTE_ZERO;
    write_block_node(allocator->buffer_base, SIZE_ZERO, &root_node);
    allocator->used_block_bytes = SIZE_ZERO;
    allocator->active_allocation_count = SIZE_ZERO;
    return ENGINE_RESULT_OK;
}

size_t freelist_allocator_free_bytes(const FreeListAllocator *allocator)
{
    if (allocator == NULL || allocator->used_block_bytes > allocator->capacity_bytes) {
        return SIZE_ZERO;
    }
    return allocator->capacity_bytes - allocator->used_block_bytes;
}

size_t freelist_allocator_active_allocations(const FreeListAllocator *allocator)
{
    return (allocator != NULL) ? allocator->active_allocation_count : SIZE_ZERO;
}
