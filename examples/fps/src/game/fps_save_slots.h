#ifndef GAME_FPS_SAVE_SLOTS_H
#define GAME_FPS_SAVE_SLOTS_H

#include <stdbool.h>
#include <stddef.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_save_slots_defs.h"
#include "game/fps_game.h"
#include "memory/allocator.h"
#include "vfs/vfs_context.h"

ENGINE_NODISCARD EngineResult fps_save_slots_query(
    VfsContext *vfs,
    Allocator *allocator,
    uint32_t slot_index,
    FpsSaveSlotMeta *out_meta);

ENGINE_NODISCARD EngineResult fps_save_slots_query_all(
    VfsContext *vfs,
    Allocator *allocator,
    FpsSaveSlotMeta out_slots[FPS_SAVE_SLOT_COUNT]);

ENGINE_NODISCARD EngineResult fps_save_slots_write(
    VfsContext *vfs,
    Allocator *allocator,
    uint32_t slot_index,
    const FpsGame *game,
    uint32_t playtime_seconds,
    const char *location_name);

ENGINE_NODISCARD EngineResult fps_save_slots_read(
    VfsContext *vfs,
    Allocator *allocator,
    uint32_t slot_index,
    FpsGame *game,
    uint32_t *out_playtime_seconds);

ENGINE_NODISCARD EngineResult fps_save_slots_delete(
    VfsContext *vfs,
    uint32_t slot_index);

ENGINE_NODISCARD bool fps_save_slots_has_any(
    VfsContext *vfs,
    Allocator *allocator);

ENGINE_NODISCARD uint32_t fps_save_slots_latest_index(
    VfsContext *vfs,
    Allocator *allocator);

#endif
