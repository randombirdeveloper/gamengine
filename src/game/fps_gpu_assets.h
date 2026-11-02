#ifndef GAME_FPS_GPU_ASSETS_H
#define GAME_FPS_GPU_ASSETS_H

#include "game/fps_gpu_view_types.h"
ENGINE_NODISCARD EngineResult fps_gpu_assets_init(FpsGpuView *view, VfsContext *vfs);
ENGINE_NODISCARD EngineResult fps_gpu_assets_resize(FpsGpuView *view, uint32_t width, uint32_t height);

#endif
