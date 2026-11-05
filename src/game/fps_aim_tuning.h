#ifndef GAME_FPS_AIM_TUNING_H
#define GAME_FPS_AIM_TUNING_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_aim_defs.h"
#include "memory/allocator.h"
#include "vfs/vfs_context.h"

ENGINE_NODISCARD EngineResult fps_aim_tuning_load(
    Allocator *allocator,
    VfsContext *vfs,
    FpsAimSettings *out_settings);

ENGINE_NODISCARD EngineResult fps_aim_tuning_validate(
    const FpsAimSettings *settings);

ENGINE_NODISCARD EngineResult fps_aim_scope_validate(
    const FpsAimWeaponScope *scope);

#endif
