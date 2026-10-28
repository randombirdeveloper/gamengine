#ifndef MEMORY_LINEAR_ARENA_H
#define MEMORY_LINEAR_ARENA_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"

typedef struct LinearArenaMarker {
    const void *owner_arena;
    size_t saved_offset_bytes;
} LinearArenaMarker;

typedef struct LinearArena {
    Allocator allocator_interface;
    Allocator *backing_allocator;
    uint8_t *buffer_base;
    size_t capacity_bytes;
    size_t backing_alignment_bytes;
    size_t offset_bytes;
    size_t peak_offset_bytes;
    bool owns_backing_buffer;
} LinearArena;

ENGINE_NODISCARD EngineResult linear_arena_create(
    Allocator *backing_allocator,
    size_t capacity_bytes,
    size_t backing_alignment_bytes,
    LinearArena *out_arena);

ENGINE_NODISCARD EngineResult linear_arena_init_from_buffer(
    void *external_buffer,
    size_t capacity_bytes,
    LinearArena *out_arena);

ENGINE_NODISCARD EngineResult linear_arena_destroy(LinearArena *arena);

Allocator *linear_arena_as_allocator(LinearArena *arena);

ENGINE_NODISCARD EngineResult linear_arena_reset(LinearArena *arena);

ENGINE_NODISCARD EngineResult linear_arena_save_marker(
    const LinearArena *arena,
    LinearArenaMarker *out_marker);

ENGINE_NODISCARD EngineResult linear_arena_restore_marker(
    LinearArena *arena,
    LinearArenaMarker marker);

size_t linear_arena_used_bytes(const LinearArena *arena);

size_t linear_arena_remaining_bytes(const LinearArena *arena);

size_t linear_arena_peak_bytes(const LinearArena *arena);

#endif
