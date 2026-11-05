#ifndef GAME_FPS_GPU_DRAW_ITEMS_H
#define GAME_FPS_GPU_DRAW_ITEMS_H

#include "game/fps_gpu_view_types.h"
#include "game/fps_render_snapshot.h"

ENGINE_NODISCARD EngineResult fps_gpu_draw_items(
    FpsGpuView *view,
    const FpsRenderSnapshot *game);

#endif
