#ifndef GAMEPLAY_GAME_SAVE_MANAGER_H
#define GAMEPLAY_GAME_SAVE_MANAGER_H

#include <stdbool.h>
#include <stddef.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "gameplay/game_save_manager_defs.h"
#include "memory/allocator.h"
#include "vfs/vfs_context.h"

ENGINE_NODISCARD EngineResult game_save_manager_compute_checksum(
    GameSaveData *data);

ENGINE_NODISCARD bool game_save_manager_verify_checksum(
    const GameSaveData *data);

ENGINE_NODISCARD EngineResult game_save_manager_save_checkpoint(
    VfsContext *vfs,
    Allocator *allocator,
    const GameSaveData *data);

ENGINE_NODISCARD EngineResult game_save_manager_load(
    const VfsContext *vfs,
    Allocator *allocator,
    GameSaveData *out_data,
    GameSaveLoadStatus *out_status);

#endif
