#include "memory/linear_arena.h"
#include <string.h>
#include "core/core_defs.h"
#include "memory/memory_defs.h"

static bool pointer_in_used_range(const LinearArena *arena, const void *ptr, size_t size_bytes)
{
    uintptr_t base_addr = (uintptr_t)arena->buffer_base;
    uintptr_t used_end_addr = base_addr + (uintptr_t)arena->offset_bytes;
    uintptr_t target_addr = (uintptr_t)ptr;

    if (target_addr < base_addr || target_addr >= used_end_addr) {
        return false;
    }
    return size_bytes <= (size_t)(used_end_addr - target_addr);
}

static EngineResult arena_allocate_aligned(
    void *allocator_state,
    size_t size_bytes,
    size_t alignment_bytes,
    void **out_memory)
{
    LinearArena *arena = (LinearArena *)allocator_state;
    uintptr_t base_addr = (uintptr_t)SIZE_ZERO;
    uintptr_t current_addr = (uintptr_t)SIZE_ZERO;
    uintptr_t mask = (uintptr_t)SIZE_ZERO;
    uintptr_t aligned_addr = (uintptr_t)SIZE_ZERO;
    size_t padding_bytes = SIZE_ZERO;
    size_t available_bytes = SIZE_ZERO;

    if (arena == NULL || arena->buffer_base == NULL || out_memory == NULL || size_bytes == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_memory = NULL;

    if (!memory_is_valid_alignment(alignment_bytes)) {
        return ENGINE_RESULT_ERR_INVALID_ALIGNMENT;
    }

    base_addr = (uintptr_t)arena->buffer_base;
    current_addr = base_addr + (uintptr_t)arena->offset_bytes;
    mask = (uintptr_t)(alignment_bytes - SIZE_ONE);

    if (current_addr > (UINTPTR_MAX - mask)) {
        return ENGINE_RESULT_ERR_NUMERIC_OVERFLOW;
    }

    aligned_addr = (current_addr + mask) & (~mask);
    padding_bytes = (size_t)(aligned_addr - current_addr);
    available_bytes = arena->capacity_bytes - arena->offset_bytes;

    if (padding_bytes > available_bytes || size_bytes > (available_bytes - padding_bytes)) {
        return ENGINE_RESULT_ERR_OUT_OF_MEMORY;
    }

    arena->offset_bytes += padding_bytes + size_bytes;
    if (arena->offset_bytes > arena->peak_offset_bytes) {
        arena->peak_offset_bytes = arena->offset_bytes;
    }

    *out_memory = (void *)aligned_addr;
    return ENGINE_RESULT_OK;
}

static EngineResult arena_reallocate_aligned(
    void *allocator_state,
    void *existing_memory,
    size_t old_size_bytes,
    size_t new_size_bytes,
    size_t alignment_bytes,
    void **out_memory)
{
    LinearArena *arena = (LinearArena *)allocator_state;
    uintptr_t existing_addr = (uintptr_t)existing_memory;
    uintptr_t arena_head_addr = (uintptr_t)SIZE_ZERO;
    void *new_slice = NULL;
    size_t copy_bytes = SIZE_ZERO;
    size_t extra_needed = SIZE_ZERO;
    EngineResult status = ENGINE_RESULT_OK;

    if (arena == NULL || arena->buffer_base == NULL || existing_memory == NULL || out_memory == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_memory = NULL;

    if (!pointer_in_used_range(arena, existing_memory, old_size_bytes)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    arena_head_addr = (uintptr_t)arena->buffer_base + (uintptr_t)arena->offset_bytes;
    if ((existing_addr + (uintptr_t)old_size_bytes) == arena_head_addr &&
        (existing_addr & (uintptr_t)(alignment_bytes - SIZE_ONE)) == (uintptr_t)SIZE_ZERO) {
        if (new_size_bytes <= old_size_bytes) {
            arena->offset_bytes -= (old_size_bytes - new_size_bytes);
            *out_memory = existing_memory;
            return ENGINE_RESULT_OK;
        }
        extra_needed = new_size_bytes - old_size_bytes;
        if (extra_needed <= (arena->capacity_bytes - arena->offset_bytes)) {
            arena->offset_bytes += extra_needed;
            if (arena->offset_bytes > arena->peak_offset_bytes) {
                arena->peak_offset_bytes = arena->offset_bytes;
            }
            *out_memory = existing_memory;
            return ENGINE_RESULT_OK;
        }
    }

    status = arena_allocate_aligned(allocator_state, new_size_bytes, alignment_bytes, &new_slice);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }

    copy_bytes = (old_size_bytes < new_size_bytes) ? old_size_bytes : new_size_bytes;
    memcpy(new_slice, existing_memory, copy_bytes);
    *out_memory = new_slice;
    return ENGINE_RESULT_OK;
}

static EngineResult arena_free_noop(
    void *allocator_state,
    void *existing_memory,
    size_t size_bytes)
{
    LinearArena *arena = (LinearArena *)allocator_state;

    if (arena == NULL || arena->buffer_base == NULL || existing_memory == NULL || size_bytes == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!pointer_in_used_range(arena, existing_memory, size_bytes)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return ENGINE_RESULT_OK;
}

static EngineResult arena_reset_vtable(void *allocator_state)
{
    return linear_arena_reset((LinearArena *)allocator_state);
}

static const AllocatorVTable k_linear_arena_vtable = {
    arena_allocate_aligned,
    arena_reallocate_aligned,
    arena_free_noop,
    arena_reset_vtable
};

EngineResult linear_arena_create(
    Allocator *backing_allocator,
    size_t capacity_bytes,
    size_t backing_alignment_bytes,
    LinearArena *out_arena)
{
    void *raw_memory = NULL;
    EngineResult status = ENGINE_RESULT_OK;

    if (backing_allocator == NULL || out_arena == NULL || capacity_bytes == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_arena = (LinearArena)CORE_ZERO_INIT;

    status = allocator_alloc(backing_allocator, capacity_bytes, backing_alignment_bytes, &raw_memory);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }

    out_arena->backing_allocator = backing_allocator;
    out_arena->buffer_base = (uint8_t *)raw_memory;
    out_arena->capacity_bytes = capacity_bytes;
    out_arena->backing_alignment_bytes = backing_alignment_bytes;
    out_arena->offset_bytes = SIZE_ZERO;
    out_arena->peak_offset_bytes = SIZE_ZERO;
    out_arena->owns_backing_buffer = true;
    out_arena->allocator_interface.vtable = &k_linear_arena_vtable;
    out_arena->allocator_interface.allocator_state = out_arena;
    return ENGINE_RESULT_OK;
}

EngineResult linear_arena_init_from_buffer(
    void *external_buffer,
    size_t capacity_bytes,
    LinearArena *out_arena)
{
    if (external_buffer == NULL || out_arena == NULL || capacity_bytes == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    *out_arena = (LinearArena)CORE_ZERO_INIT;
    out_arena->buffer_base = (uint8_t *)external_buffer;
    out_arena->capacity_bytes = capacity_bytes;
    out_arena->backing_alignment_bytes = MEMORY_MIN_ALIGNMENT_BYTES;
    out_arena->owns_backing_buffer = false;
    out_arena->allocator_interface.vtable = &k_linear_arena_vtable;
    out_arena->allocator_interface.allocator_state = out_arena;
    return ENGINE_RESULT_OK;
}

EngineResult linear_arena_destroy(LinearArena *arena)
{
    EngineResult status = ENGINE_RESULT_OK;

    if (arena == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    if (arena->owns_backing_buffer && arena->buffer_base != NULL) {
        status = allocator_free(arena->backing_allocator, arena->buffer_base, arena->capacity_bytes);
        if (status != ENGINE_RESULT_OK) {
            return status;
        }
    }

    *arena = (LinearArena)CORE_ZERO_INIT;
    return ENGINE_RESULT_OK;
}

Allocator *linear_arena_as_allocator(LinearArena *arena)
{
    if (arena == NULL || arena->buffer_base == NULL) {
        return NULL;
    }
    arena->allocator_interface.allocator_state = arena;
    return &arena->allocator_interface;
}

EngineResult linear_arena_reset(LinearArena *arena)
{
    if (arena == NULL || arena->buffer_base == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    arena->offset_bytes = SIZE_ZERO;
    return ENGINE_RESULT_OK;
}

EngineResult linear_arena_save_marker(
    const LinearArena *arena,
    LinearArenaMarker *out_marker)
{
    if (arena == NULL || arena->buffer_base == NULL || out_marker == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    out_marker->owner_arena = arena;
    out_marker->saved_offset_bytes = arena->offset_bytes;
    return ENGINE_RESULT_OK;
}

EngineResult linear_arena_restore_marker(
    LinearArena *arena,
    LinearArenaMarker marker)
{
    if (arena == NULL ||
        arena->buffer_base == NULL ||
        marker.owner_arena != arena ||
        marker.saved_offset_bytes > arena->offset_bytes) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    arena->offset_bytes = marker.saved_offset_bytes;
    return ENGINE_RESULT_OK;
}

size_t linear_arena_used_bytes(const LinearArena *arena)
{
    if (arena == NULL) {
        return SIZE_ZERO;
    }
    return arena->offset_bytes;
}

size_t linear_arena_remaining_bytes(const LinearArena *arena)
{
    if (arena == NULL || arena->offset_bytes > arena->capacity_bytes) {
        return SIZE_ZERO;
    }
    return arena->capacity_bytes - arena->offset_bytes;
}

size_t linear_arena_peak_bytes(const LinearArena *arena)
{
    if (arena == NULL) {
        return SIZE_ZERO;
    }
    return arena->peak_offset_bytes;
}
