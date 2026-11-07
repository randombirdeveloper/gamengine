#ifndef GAME_FPS_GPU_MATERIAL_H
#define GAME_FPS_GPU_MATERIAL_H
#include "game/fps_gpu_view_types.h"
Vec4 fps_gpu_material_tint(const FpsGpuView *view, uint32_t color);
ENGINE_NODISCARD EngineResult fps_gpu_draw_mesh(FpsGpuView *view, uint32_t slot, Mat4 model, uint32_t color);
typedef struct FpsGpuSkinnedDraw {
    uint32_t skinned_slot;
    uint32_t albedo_slot;
    Mat4 model;
    uint32_t color;
    const Mat4 *palette;
    uint32_t joint_count;
} FpsGpuSkinnedDraw;
ENGINE_NODISCARD EngineResult fps_gpu_material_draw_skinned(FpsGpuView *view, const FpsGpuSkinnedDraw *draw);
#endif
