#ifndef MEMORY_ALLOCATOR_H
#define MEMORY_ALLOCATOR_H

#include <stdbool.h>
#include <stddef.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"

typedef struct AllocatorVTable {
    EngineResult (*allocate_aligned)(
        void *allocator_state,
        size_t size_bytes,
        size_t alignment_bytes,
        void **out_memory);
    EngineResult (*reallocate_aligned)(
        void *allocator_state,
        void *existing_memory,
        size_t old_size_bytes,
        size_t new_size_bytes,
        size_t alignment_bytes,
        void **out_memory);
    EngineResult (*free_aligned)(
        void *allocator_state,
        void *existing_memory,
        size_t size_bytes);
    EngineResult (*reset_all)(void *allocator_state);
} AllocatorVTable;

typedef struct Allocator {
    const AllocatorVTable *vtable;
    void *allocator_state;
} Allocator;

bool memory_is_power_of_two(size_t value);

bool memory_is_valid_alignment(size_t alignment_bytes);

ENGINE_NODISCARD EngineResult memory_align_up_checked(
    size_t value,
    size_t alignment_bytes,
    size_t *out_aligned);

ENGINE_NODISCARD EngineResult memory_add_size_checked(
    size_t left_bytes,
    size_t right_bytes,
    size_t *out_sum_bytes);

ENGINE_NODISCARD EngineResult memory_multiply_size_checked(
    size_t element_count,
    size_t element_stride_bytes,
    size_t *out_total_bytes);

ENGINE_NODISCARD EngineResult allocator_alloc(
    Allocator *allocator,
    size_t size_bytes,
    size_t alignment_bytes,
    void **out_memory);

ENGINE_NODISCARD EngineResult allocator_alloc_zeroed(
    Allocator *allocator,
    size_t size_bytes,
    size_t alignment_bytes,
    void **out_memory);

ENGINE_NODISCARD EngineResult allocator_alloc_array_zeroed(
    Allocator *allocator,
    size_t element_count,
    size_t element_stride_bytes,
    size_t alignment_bytes,
    void **out_memory);

ENGINE_NODISCARD EngineResult allocator_realloc(
    Allocator *allocator,
    void *existing_memory,
    size_t old_size_bytes,
    size_t new_size_bytes,
    size_t alignment_bytes,
    void **out_memory);

ENGINE_NODISCARD EngineResult allocator_free(
    Allocator *allocator,
    void *memory_block,
    size_t size_bytes);

ENGINE_NODISCARD EngineResult allocator_reset(Allocator *allocator);

#endif
