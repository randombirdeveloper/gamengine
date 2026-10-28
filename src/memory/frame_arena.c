#include "memory/frame_arena.h"
#include "core/core_defs.h"

EngineResult frame_arena_create(
    Allocator *backing_allocator,
    size_t capacity_bytes,
    size_t alignment_bytes,
    FrameArena *out_frame_arena)
{
    EngineResult status = ENGINE_RESULT_OK;

    if (out_frame_arena == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_frame_arena = (FrameArena)CORE_ZERO_INIT;

    status = linear_arena_create(
        backing_allocator,
        capacity_bytes,
        alignment_bytes,
        &out_frame_arena->arena);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }

    out_frame_arena->frame_index = U64_ZERO;
    out_frame_arena->last_frame_used_bytes = SIZE_ZERO;
    out_frame_arena->high_water_mark_bytes = SIZE_ZERO;
    return ENGINE_RESULT_OK;
}

EngineResult frame_arena_destroy(FrameArena *frame_arena)
{
    EngineResult status = ENGINE_RESULT_OK;

    if (frame_arena == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    status = linear_arena_destroy(&frame_arena->arena);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }

    *frame_arena = (FrameArena)CORE_ZERO_INIT;
    return ENGINE_RESULT_OK;
}

EngineResult frame_arena_begin_frame(FrameArena *frame_arena)
{
    size_t previous_used = SIZE_ZERO;
    EngineResult status = ENGINE_RESULT_OK;

    if (frame_arena == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    previous_used = linear_arena_used_bytes(&frame_arena->arena);
    frame_arena->last_frame_used_bytes = previous_used;
    if (previous_used > frame_arena->high_water_mark_bytes) {
        frame_arena->high_water_mark_bytes = previous_used;
    }

    status = linear_arena_reset(&frame_arena->arena);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }

    frame_arena->frame_index += U64_ONE;
    return ENGINE_RESULT_OK;
}

Allocator *frame_arena_as_allocator(FrameArena *frame_arena)
{
    if (frame_arena == NULL) {
        return NULL;
    }
    return linear_arena_as_allocator(&frame_arena->arena);
}

uint64_t frame_arena_current_frame(const FrameArena *frame_arena)
{
    if (frame_arena == NULL) {
        return U64_ZERO;
    }
    return frame_arena->frame_index;
}

size_t frame_arena_used_bytes(const FrameArena *frame_arena)
{
    if (frame_arena == NULL) {
        return SIZE_ZERO;
    }
    return linear_arena_used_bytes(&frame_arena->arena);
}

size_t frame_arena_high_water_mark_bytes(const FrameArena *frame_arena)
{
    size_t current_used = SIZE_ZERO;

    if (frame_arena == NULL) {
        return SIZE_ZERO;
    }
    current_used = linear_arena_used_bytes(&frame_arena->arena);
    if (current_used > frame_arena->high_water_mark_bytes) {
        return current_used;
    }
    return frame_arena->high_water_mark_bytes;
}
