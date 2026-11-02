#ifndef GAME_FPS_LEVEL_SETTINGS_H
#define GAME_FPS_LEVEL_SETTINGS_H

#include "game/fps_hospital.h"
#include "vfs/vfs_context.h"

ENGINE_NODISCARD EngineResult fps_level_settings_load(Allocator *allocator, VfsContext *vfs, FpsHospital *out_hospital);

#endif
