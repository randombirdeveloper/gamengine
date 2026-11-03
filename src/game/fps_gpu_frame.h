#ifndef GAME_FPS_GPU_FRAME_H
#define GAME_FPS_GPU_FRAME_H
#include "game/fps_render_snapshot.h"
#include "game/fps_gpu_view_types.h"
ENGINE_NODISCARD EngineResult fps_gpu_frame_prepare_hud(FpsGpuView *view, const FpsRenderSnapshot *game);
ENGINE_NODISCARD EngineResult fps_gpu_frame_record(FpsGpuView *view, const FpsRenderSnapshot *game, RhiTextureHandle target);
#endif
