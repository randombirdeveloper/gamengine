#ifndef GAME_FPS_GPU_VIEW_H
#define GAME_FPS_GPU_VIEW_H

#include "game/fps_render_snapshot.h"
#include "renderer/rhi/rhi_device.h"
#include "vfs/vfs_context.h"

typedef struct FpsGpuView FpsGpuView;
struct FpsHudTexts;
void fps_gpu_view_set_hud_texts(FpsGpuView *view, const struct FpsHudTexts *texts);
ENGINE_NODISCARD EngineResult fps_gpu_view_create(Allocator *allocator, RhiDevice *device, VfsContext *vfs, FpsGpuView **out_view);
ENGINE_NODISCARD EngineResult fps_gpu_view_render(FpsGpuView *view, const FpsRenderSnapshot *game);
EngineResult fps_gpu_view_destroy(FpsGpuView *view);

#endif
