#ifndef GAME_FPS_GPU_VIEW_H
#define GAME_FPS_GPU_VIEW_H

#include "game/fps_feedback_events.h"
#include "game/fps_render_snapshot.h"
#include "renderer/rhi/rhi_device.h"
#include "vfs/vfs_context.h"

typedef struct FpsGpuView FpsGpuView;
struct FpsHudTexts;
struct InputActionMap;
struct I18nContext;
void fps_gpu_view_set_hud_texts(FpsGpuView *view, const struct FpsHudTexts *texts);
void fps_gpu_view_set_input_context(FpsGpuView *view, const struct InputActionMap *action_map, struct I18nContext *i18n);
void fps_gpu_view_set_frame_clock(FpsGpuView *view, uint64_t frame_id, float frame_delta_time);
ENGINE_NODISCARD EngineResult fps_gpu_view_create(Allocator *allocator, RhiDevice *device, VfsContext *vfs, FpsGpuView **out_view);
ENGINE_NODISCARD EngineResult fps_gpu_view_render(FpsGpuView *view, const FpsRenderSnapshot *game);
ENGINE_NODISCARD EngineResult fps_gpu_view_consume_feedback_event(FpsGpuView *view, const FpsFeedbackEvent *event, const FpsHospital *hospital);
ENGINE_NODISCARD EngineResult fps_gpu_view_consume_hud_event(FpsGpuView *view, const FpsFeedbackEvent *event);
ENGINE_NODISCARD EngineResult fps_gpu_view_update_effects(FpsGpuView *view, float delta_time, const FpsHospital *hospital);
ENGINE_NODISCARD EngineResult fps_gpu_view_reset(FpsGpuView *view);
EngineResult fps_gpu_view_destroy(FpsGpuView *view);

#endif
