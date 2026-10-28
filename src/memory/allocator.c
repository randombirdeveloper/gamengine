#include "memory/allocator.h"
#include <stdint.h>
#include <string.h>
#include "core/core_defs.h"
#include "memory/memory_defs.h"

bool memory_is_power_of_two(size_t value)
{
    return value != SIZE_ZERO && (value & (value - SIZE_ONE)) == SIZE_ZERO;
}

bool memory_is_valid_alignment(size_t alignment_bytes)
{
    return memory_is_power_of_two(alignment_bytes) &&
           alignment_bytes >= MEMORY_MIN_ALIGNMENT_BYTES &&
           alignment_bytes <= MEMORY_MAX_ALIGNMENT_BYTES;
}

EngineResult memory_align_up_checked(
    size_t value,
    size_t alignment_bytes,
    size_t *out_aligned)
{
    size_t mask = SIZE_ZERO;

    if (out_aligned == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_aligned = SIZE_ZERO;

    if (!memory_is_valid_alignment(alignment_bytes)) {
        return ENGINE_RESULT_ERR_INVALID_ALIGNMENT;
    }

    mask = alignment_bytes - SIZE_ONE;
    if (value > (SIZE_MAX - mask)) {
        return ENGINE_RESULT_ERR_NUMERIC_OVERFLOW;
    }

    *out_aligned = (value + mask) & (~mask);
    return ENGINE_RESULT_OK;
}

EngineResult memory_add_size_checked(
    size_t left_bytes,
    size_t right_bytes,
    size_t *out_sum_bytes)
{
    if (out_sum_bytes == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_sum_bytes = SIZE_ZERO;

    if (left_bytes > (SIZE_MAX - right_bytes)) {
        return ENGINE_RESULT_ERR_NUMERIC_OVERFLOW;
    }

    *out_sum_bytes = left_bytes + right_bytes;
    return ENGINE_RESULT_OK;
}

EngineResult memory_multiply_size_checked(
    size_t element_count,
    size_t element_stride_bytes,
    size_t *out_total_bytes)
{
    if (out_total_bytes == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_total_bytes = SIZE_ZERO;

    if (element_count != SIZE_ZERO && element_stride_bytes > (SIZE_MAX / element_count)) {
        return ENGINE_RESULT_ERR_NUMERIC_OVERFLOW;
    }

    *out_total_bytes = element_count * element_stride_bytes;
    return ENGINE_RESULT_OK;
}

EngineResult allocator_alloc(
    Allocator *allocator,
    size_t size_bytes,
    size_t alignment_bytes,
    void **out_memory)
{
    EngineResult status = ENGINE_RESULT_OK;
    void *allocated_ptr = NULL;
    uintptr_t address_value = (uintptr_t)SIZE_ZERO;

    if (out_memory == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_memory = NULL;

    if (allocator == NULL ||
        allocator->vtable == NULL ||
        allocator->vtable->allocate_aligned == NULL ||
        size_bytes == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!memory_is_valid_alignment(alignment_bytes)) {
        return ENGINE_RESULT_ERR_INVALID_ALIGNMENT;
    }

    status = allocator->vtable->allocate_aligned(
        allocator->allocator_state,
        size_bytes,
        alignment_bytes,
        &allocated_ptr);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    if (allocated_ptr == NULL) {
        return ENGINE_RESULT_ERR_OUT_OF_MEMORY;
    }

    address_value = (uintptr_t)allocated_ptr;
    if ((address_value & (uintptr_t)(alignment_bytes - SIZE_ONE)) != (uintptr_t)SIZE_ZERO) {
        if (allocator->vtable->free_aligned != NULL) {
            (void)allocator->vtable->free_aligned(
                allocator->allocator_state,
                allocated_ptr,
                size_bytes);
        }
        return ENGINE_RESULT_ERR_INVALID_ALIGNMENT;
    }

    *out_memory = allocated_ptr;
    return ENGINE_RESULT_OK;
}

EngineResult allocator_alloc_zeroed(
    Allocator *allocator,
    size_t size_bytes,
    size_t alignment_bytes,
    void **out_memory)
{
    EngineResult status = allocator_alloc(allocator, size_bytes, alignment_bytes, out_memory);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    memset(*out_memory, BYTE_ZERO, size_bytes);
    return ENGINE_RESULT_OK;
}

EngineResult allocator_alloc_array_zeroed(
    Allocator *allocator,
    size_t element_count,
    size_t element_stride_bytes,
    size_t alignment_bytes,
    void **out_memory)
{
    size_t total_bytes = SIZE_ZERO;
    EngineResult status = ENGINE_RESULT_OK;

    if (out_memory == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_memory = NULL;

    status = memory_multiply_size_checked(element_count, element_stride_bytes, &total_bytes);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }

    return allocator_alloc_zeroed(allocator, total_bytes, alignment_bytes, out_memory);
}

EngineResult allocator_realloc(
    Allocator *allocator,
    void *existing_memory,
    size_t old_size_bytes,
    size_t new_size_bytes,
    size_t alignment_bytes,
    void **out_memory)
{
    if (out_memory == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_memory = NULL;

    if (existing_memory == NULL) {
        if (old_size_bytes != SIZE_ZERO) {
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
        return allocator_alloc(allocator, new_size_bytes, alignment_bytes, out_memory);
    }

    if (allocator == NULL ||
        allocator->vtable == NULL ||
        allocator->vtable->reallocate_aligned == NULL ||
        old_size_bytes == SIZE_ZERO ||
        new_size_bytes == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!memory_is_valid_alignment(alignment_bytes)) {
        return ENGINE_RESULT_ERR_INVALID_ALIGNMENT;
    }

    return allocator->vtable->reallocate_aligned(
        allocator->allocator_state,
        existing_memory,
        old_size_bytes,
        new_size_bytes,
        alignment_bytes,
        out_memory);
}

EngineResult allocator_free(
    Allocator *allocator,
    void *memory_block,
    size_t size_bytes)
{
    if (allocator == NULL ||
        allocator->vtable == NULL ||
        allocator->vtable->free_aligned == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (memory_block == NULL && size_bytes == SIZE_ZERO) {
        return ENGINE_RESULT_OK;
    }
    if (memory_block == NULL || size_bytes == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    return allocator->vtable->free_aligned(
        allocator->allocator_state,
        memory_block,
        size_bytes);
}

EngineResult allocator_reset(Allocator *allocator)
{
    if (allocator == NULL ||
        allocator->vtable == NULL ||
        allocator->vtable->reset_all == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    return allocator->vtable->reset_all(allocator->allocator_state);
}
