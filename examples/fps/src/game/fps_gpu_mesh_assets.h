#ifndef GAME_FPS_GPU_MESH_ASSETS_H
#define GAME_FPS_GPU_MESH_ASSETS_H

#include "game/fps_gpu_view_types.h"

ENGINE_NODISCARD EngineResult fps_gpu_mesh_assets_upload_primitives(FpsGpuView *view);
ENGINE_NODISCARD EngineResult fps_gpu_mesh_assets_upload(FpsGpuView *view, VfsContext *vfs);

#endif
