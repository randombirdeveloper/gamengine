#ifndef CONTAINERS_RING_BUFFER_H
#define CONTAINERS_RING_BUFFER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"

typedef struct RingBufferConfig {
    size_t element_stride_bytes;
    size_t element_alignment_bytes;
    size_t element_capacity;
} RingBufferConfig;

typedef struct RingBuffer {
    Allocator *allocator;
    uint8_t *buffer_bytes;
    size_t element_stride_bytes;
    size_t element_capacity;
    size_t head_index;
    size_t tail_index;
    size_t active_count;
} RingBuffer;

ENGINE_NODISCARD EngineResult ring_buffer_create(
    Allocator *allocator,
    const RingBufferConfig *config,
    RingBuffer *out_ring);

ENGINE_NODISCARD EngineResult ring_buffer_destroy(RingBuffer *ring);

void ring_buffer_clear(RingBuffer *ring);

ENGINE_NODISCARD EngineResult ring_buffer_push_back(
    RingBuffer *ring,
    const void *element_data);

ENGINE_NODISCARD EngineResult ring_buffer_push_overwrite(
    RingBuffer *ring,
    const void *element_data);

ENGINE_NODISCARD EngineResult ring_buffer_pop_front(
    RingBuffer *ring,
    void *out_element);

const void *ring_buffer_peek_front_const(const RingBuffer *ring);

const void *ring_buffer_at_offset_const(const RingBuffer *ring, size_t logical_offset);

size_t ring_buffer_count(const RingBuffer *ring);

size_t ring_buffer_capacity(const RingBuffer *ring);

bool ring_buffer_is_empty(const RingBuffer *ring);

bool ring_buffer_is_full(const RingBuffer *ring);

#endif
