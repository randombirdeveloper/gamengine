#ifndef CONTAINERS_DENSE_ARRAY_H
#define CONTAINERS_DENSE_ARRAY_H

#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"

typedef struct DenseArrayConfig {
    size_t element_stride_bytes;
    size_t element_alignment_bytes;
    size_t initial_capacity;
} DenseArrayConfig;

typedef struct DenseArray {
    Allocator *allocator;
    uint8_t *data_bytes;
    size_t element_stride_bytes;
    size_t element_alignment_bytes;
    size_t element_count;
    size_t element_capacity;
} DenseArray;

ENGINE_NODISCARD EngineResult dense_array_create(
    Allocator *allocator,
    const DenseArrayConfig *config,
    DenseArray *out_array);

ENGINE_NODISCARD EngineResult dense_array_destroy(DenseArray *array);

ENGINE_NODISCARD EngineResult dense_array_reserve(
    DenseArray *array,
    size_t minimum_capacity);

void dense_array_clear(DenseArray *array);

ENGINE_NODISCARD EngineResult dense_array_push_back(
    DenseArray *array,
    const void *element_data,
    size_t *out_inserted_index);

ENGINE_NODISCARD EngineResult dense_array_pop_back(
    DenseArray *array,
    void *out_removed_element);

ENGINE_NODISCARD EngineResult dense_array_swap_remove(
    DenseArray *array,
    size_t remove_index,
    void *out_removed_element);

void *dense_array_get_mutable(DenseArray *array, size_t index);

const void *dense_array_get_const(const DenseArray *array, size_t index);

void *dense_array_raw_data(DenseArray *array);

const void *dense_array_raw_data_const(const DenseArray *array);

size_t dense_array_count(const DenseArray *array);

size_t dense_array_capacity(const DenseArray *array);

#endif
