#ifndef GAME_FPS_GPU_LIGHTING_H
#define GAME_FPS_GPU_LIGHTING_H
#include "game/fps_gpu_view_types.h"
#include "game/fps_render_snapshot.h"
ENGINE_NODISCARD EngineResult fps_gpu_lighting_create(FpsGpuView *view, VfsContext *vfs);
ENGINE_NODISCARD EngineResult fps_gpu_lighting_prepare(FpsGpuView *view, const FpsRenderSnapshot *snapshot);
ENGINE_NODISCARD EngineResult fps_gpu_lighting_draw_fixtures(FpsGpuView *view, const FpsRenderSnapshot *snapshot);
#endif
