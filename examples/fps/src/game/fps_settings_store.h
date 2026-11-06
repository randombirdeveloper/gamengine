#ifndef GAME_FPS_SETTINGS_STORE_H
#define GAME_FPS_SETTINGS_STORE_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_settings.h"
#include "memory/allocator.h"
#include "vfs/vfs_context.h"

ENGINE_NODISCARD EngineResult fps_settings_store_load(
    FpsSettings *out_settings,
    VfsContext *vfs,
    Allocator *scratch);

ENGINE_NODISCARD EngineResult fps_settings_store_save(
    const FpsSettings *settings,
    VfsContext *vfs);

#endif
