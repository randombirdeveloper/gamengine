#include "containers/dense_array.h"
#include <string.h>
#include "containers/dense_array_defs.h"
#include "core/core_defs.h"

static EngineResult compute_grown_capacity(
    size_t current_capacity,
    size_t required_capacity,
    size_t *out_capacity)
{
    size_t candidate = current_capacity;
    EngineResult status = ENGINE_RESULT_OK;

    if (candidate == SIZE_ZERO) {
        candidate = DENSE_ARRAY_MIN_GROWTH_CAPACITY;
    }
    while (candidate < required_capacity) {
        size_t doubled = SIZE_ZERO;
        status = memory_multiply_size_checked(candidate, DENSE_ARRAY_GROWTH_FACTOR, &doubled);
        if (status != ENGINE_RESULT_OK) {
            candidate = required_capacity;
            break;
        }
        candidate = doubled;
    }

    *out_capacity = candidate;
    return ENGINE_RESULT_OK;
}

EngineResult dense_array_create(
    Allocator *allocator,
    const DenseArrayConfig *config,
    DenseArray *out_array)
{
    EngineResult status = ENGINE_RESULT_OK;

    if (allocator == NULL || config == NULL || out_array == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_array = (DenseArray)CORE_ZERO_INIT;

    if (config->element_stride_bytes == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!memory_is_valid_alignment(config->element_alignment_bytes)) {
        return ENGINE_RESULT_ERR_INVALID_ALIGNMENT;
    }

    out_array->allocator = allocator;
    out_array->element_stride_bytes = config->element_stride_bytes;
    out_array->element_alignment_bytes = config->element_alignment_bytes;

    if (config->initial_capacity > SIZE_ZERO) {
        status = dense_array_reserve(out_array, config->initial_capacity);
        if (status != ENGINE_RESULT_OK) {
            *out_array = (DenseArray)CORE_ZERO_INIT;
            return status;
        }
    }

    return ENGINE_RESULT_OK;
}

EngineResult dense_array_destroy(DenseArray *array)
{
    size_t allocated_bytes = SIZE_ZERO;
    EngineResult status = ENGINE_RESULT_OK;

    if (array == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    if (array->data_bytes != NULL && array->allocator != NULL) {
        allocated_bytes = array->element_capacity * array->element_stride_bytes;
        status = allocator_free(array->allocator, array->data_bytes, allocated_bytes);
        if (status != ENGINE_RESULT_OK) {
            return status;
        }
    }

    *array = (DenseArray)CORE_ZERO_INIT;
    return ENGINE_RESULT_OK;
}

EngineResult dense_array_reserve(
    DenseArray *array,
    size_t minimum_capacity)
{
    size_t old_bytes = SIZE_ZERO;
    size_t new_bytes = SIZE_ZERO;
    void *new_buffer = NULL;
    EngineResult status = ENGINE_RESULT_OK;

    if (array == NULL || array->allocator == NULL || array->element_stride_bytes == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (minimum_capacity <= array->element_capacity) {
        return ENGINE_RESULT_OK;
    }

    status = memory_multiply_size_checked(minimum_capacity, array->element_stride_bytes, &new_bytes);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }

    old_bytes = array->element_capacity * array->element_stride_bytes;
    status = allocator_realloc(
        array->allocator,
        array->data_bytes,
        old_bytes,
        new_bytes,
        array->element_alignment_bytes,
        &new_buffer);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }

    array->data_bytes = (uint8_t *)new_buffer;
    array->element_capacity = minimum_capacity;
    return ENGINE_RESULT_OK;
}

void dense_array_clear(DenseArray *array)
{
    if (array != NULL) {
        array->element_count = SIZE_ZERO;
    }
}

EngineResult dense_array_push_back(
    DenseArray *array,
    const void *element_data,
    size_t *out_inserted_index)
{
    size_t target_capacity = SIZE_ZERO;
    size_t required_count = SIZE_ZERO;
    uint8_t *dest_ptr = NULL;
    EngineResult status = ENGINE_RESULT_OK;

    if (array == NULL || element_data == NULL || array->allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    status = memory_add_size_checked(array->element_count, SIZE_ONE, &required_count);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }

    if (required_count > array->element_capacity) {
        (void)compute_grown_capacity(array->element_capacity, required_count, &target_capacity);
        status = dense_array_reserve(array, target_capacity);
        if (status != ENGINE_RESULT_OK) {
            return status;
        }
    }

    dest_ptr = array->data_bytes + (array->element_count * array->element_stride_bytes);
    memcpy(dest_ptr, element_data, array->element_stride_bytes);
    if (out_inserted_index != NULL) {
        *out_inserted_index = array->element_count;
    }
    array->element_count = required_count;
    return ENGINE_RESULT_OK;
}

EngineResult dense_array_pop_back(
    DenseArray *array,
    void *out_removed_element)
{
    size_t last_index = SIZE_ZERO;
    const uint8_t *src_ptr = NULL;

    if (array == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (array->element_count == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }

    last_index = array->element_count - SIZE_ONE;
    if (out_removed_element != NULL) {
        src_ptr = array->data_bytes + (last_index * array->element_stride_bytes);
        memcpy(out_removed_element, src_ptr, array->element_stride_bytes);
    }

    array->element_count = last_index;
    return ENGINE_RESULT_OK;
}

EngineResult dense_array_swap_remove(
    DenseArray *array,
    size_t remove_index,
    void *out_removed_element)
{
    size_t last_index = SIZE_ZERO;
    uint8_t *remove_ptr = NULL;
    const uint8_t *last_ptr = NULL;

    if (array == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (remove_index >= array->element_count) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }

    last_index = array->element_count - SIZE_ONE;
    remove_ptr = array->data_bytes + (remove_index * array->element_stride_bytes);
    if (out_removed_element != NULL) {
        memcpy(out_removed_element, remove_ptr, array->element_stride_bytes);
    }
    if (remove_index < last_index) {
        last_ptr = array->data_bytes + (last_index * array->element_stride_bytes);
        memcpy(remove_ptr, last_ptr, array->element_stride_bytes);
    }

    array->element_count = last_index;
    return ENGINE_RESULT_OK;
}

void *dense_array_get_mutable(DenseArray *array, size_t index)
{
    if (array == NULL || array->data_bytes == NULL || index >= array->element_count) {
        return NULL;
    }
    return array->data_bytes + (index * array->element_stride_bytes);
}

const void *dense_array_get_const(const DenseArray *array, size_t index)
{
    if (array == NULL || array->data_bytes == NULL || index >= array->element_count) {
        return NULL;
    }
    return array->data_bytes + (index * array->element_stride_bytes);
}

void *dense_array_raw_data(DenseArray *array)
{
    if (array == NULL) {
        return NULL;
    }
    return array->data_bytes;
}

const void *dense_array_raw_data_const(const DenseArray *array)
{
    if (array == NULL) {
        return NULL;
    }
    return array->data_bytes;
}

size_t dense_array_count(const DenseArray *array)
{
    if (array == NULL) {
        return SIZE_ZERO;
    }
    return array->element_count;
}

size_t dense_array_capacity(const DenseArray *array)
{
    if (array == NULL) {
        return SIZE_ZERO;
    }
    return array->element_capacity;
}
