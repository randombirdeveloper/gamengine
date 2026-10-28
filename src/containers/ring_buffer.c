#include "containers/ring_buffer.h"
#include <string.h>
#include "containers/ring_buffer_defs.h"
#include "core/core_defs.h"

EngineResult ring_buffer_create(
    Allocator *allocator,
    const RingBufferConfig *config,
    RingBuffer *out_ring)
{
    EngineResult status = ENGINE_RESULT_OK;

    if (allocator == NULL || config == NULL || out_ring == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_ring = (RingBuffer)CORE_ZERO_INIT;

    if (config->element_stride_bytes == SIZE_ZERO ||
        config->element_capacity < RING_BUFFER_MIN_CAPACITY) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    status = allocator_alloc_array_zeroed(
        allocator,
        config->element_capacity,
        config->element_stride_bytes,
        config->element_alignment_bytes,
        (void **)&out_ring->buffer_bytes);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }

    out_ring->allocator = allocator;
    out_ring->element_stride_bytes = config->element_stride_bytes;
    out_ring->element_capacity = config->element_capacity;
    return ENGINE_RESULT_OK;
}

EngineResult ring_buffer_destroy(RingBuffer *ring)
{
    size_t total_bytes = SIZE_ZERO;
    EngineResult status = ENGINE_RESULT_OK;

    if (ring == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    if (ring->buffer_bytes != NULL && ring->allocator != NULL) {
        total_bytes = ring->element_capacity * ring->element_stride_bytes;
        status = allocator_free(ring->allocator, ring->buffer_bytes, total_bytes);
        if (status != ENGINE_RESULT_OK) {
            return status;
        }
    }

    *ring = (RingBuffer)CORE_ZERO_INIT;
    return ENGINE_RESULT_OK;
}

void ring_buffer_clear(RingBuffer *ring)
{
    if (ring == NULL) {
        return;
    }
    ring->head_index = SIZE_ZERO;
    ring->tail_index = SIZE_ZERO;
    ring->active_count = SIZE_ZERO;
}

EngineResult ring_buffer_push_back(
    RingBuffer *ring,
    const void *element_data)
{
    uint8_t *dest = NULL;

    if (ring == NULL || ring->buffer_bytes == NULL || element_data == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (ring->active_count >= ring->element_capacity) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }

    dest = ring->buffer_bytes + (ring->tail_index * ring->element_stride_bytes);
    memcpy(dest, element_data, ring->element_stride_bytes);
    ring->tail_index = (ring->tail_index + SIZE_ONE) % ring->element_capacity;
    ring->active_count += SIZE_ONE;
    return ENGINE_RESULT_OK;
}

EngineResult ring_buffer_push_overwrite(
    RingBuffer *ring,
    const void *element_data)
{
    uint8_t *dest = NULL;

    if (ring == NULL || ring->buffer_bytes == NULL || element_data == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    dest = ring->buffer_bytes + (ring->tail_index * ring->element_stride_bytes);
    memcpy(dest, element_data, ring->element_stride_bytes);
    ring->tail_index = (ring->tail_index + SIZE_ONE) % ring->element_capacity;

    if (ring->active_count == ring->element_capacity) {
        ring->head_index = (ring->head_index + SIZE_ONE) % ring->element_capacity;
    } else {
        ring->active_count += SIZE_ONE;
    }
    return ENGINE_RESULT_OK;
}

EngineResult ring_buffer_pop_front(
    RingBuffer *ring,
    void *out_element)
{
    const uint8_t *src = NULL;

    if (ring == NULL || ring->buffer_bytes == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (ring->active_count == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }

    if (out_element != NULL) {
        src = ring->buffer_bytes + (ring->head_index * ring->element_stride_bytes);
        memcpy(out_element, src, ring->element_stride_bytes);
    }

    ring->head_index = (ring->head_index + SIZE_ONE) % ring->element_capacity;
    ring->active_count -= SIZE_ONE;
    return ENGINE_RESULT_OK;
}

const void *ring_buffer_peek_front_const(const RingBuffer *ring)
{
    if (ring == NULL || ring->buffer_bytes == NULL || ring->active_count == SIZE_ZERO) {
        return NULL;
    }
    return ring->buffer_bytes + (ring->head_index * ring->element_stride_bytes);
}

const void *ring_buffer_at_offset_const(const RingBuffer *ring, size_t logical_offset)
{
    size_t physical_index = SIZE_ZERO;

    if (ring == NULL || ring->buffer_bytes == NULL || logical_offset >= ring->active_count) {
        return NULL;
    }
    physical_index = (ring->head_index + logical_offset) % ring->element_capacity;
    return ring->buffer_bytes + (physical_index * ring->element_stride_bytes);
}

size_t ring_buffer_count(const RingBuffer *ring)
{
    if (ring == NULL) {
        return SIZE_ZERO;
    }
    return ring->active_count;
}

size_t ring_buffer_capacity(const RingBuffer *ring)
{
    if (ring == NULL) {
        return SIZE_ZERO;
    }
    return ring->element_capacity;
}

bool ring_buffer_is_empty(const RingBuffer *ring)
{
    if (ring == NULL) {
        return true;
    }
    return ring->active_count == SIZE_ZERO;
}

bool ring_buffer_is_full(const RingBuffer *ring)
{
    if (ring == NULL || ring->element_capacity == SIZE_ZERO) {
        return false;
    }
    return ring->active_count == ring->element_capacity;
}
