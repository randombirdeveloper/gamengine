#ifndef MEMORY_FRAME_ARENA_H
#define MEMORY_FRAME_ARENA_H

#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"
#include "memory/linear_arena.h"

typedef struct FrameArena {
    LinearArena arena;
    uint64_t frame_index;
    size_t last_frame_used_bytes;
    size_t high_water_mark_bytes;
} FrameArena;

ENGINE_NODISCARD EngineResult frame_arena_create(
    Allocator *backing_allocator,
    size_t capacity_bytes,
    size_t alignment_bytes,
    FrameArena *out_frame_arena);

ENGINE_NODISCARD EngineResult frame_arena_destroy(FrameArena *frame_arena);

ENGINE_NODISCARD EngineResult frame_arena_begin_frame(FrameArena *frame_arena);

Allocator *frame_arena_as_allocator(FrameArena *frame_arena);

uint64_t frame_arena_current_frame(const FrameArena *frame_arena);

size_t frame_arena_used_bytes(const FrameArena *frame_arena);

size_t frame_arena_high_water_mark_bytes(const FrameArena *frame_arena);

#endif
