#ifndef GAME_FPS_GPU_DRAW_H
#define GAME_FPS_GPU_DRAW_H
#include "game/fps_render_snapshot.h"
#include "game/fps_gpu_view_types.h"

Mat4 fps_gpu_camera_matrix(const FpsPlayer *player, float aspect, const FpsRenderSettings *settings);
Mat4 fps_gpu_camera_matrix_recoil(
    const FpsPlayer *player, float aspect, const FpsRenderSettings *settings, float recoil_pitch, float recoil_yaw);
Mat4 fps_gpu_camera_matrix_from_pose(
    Vec3 eye, Quat orientation, float aspect, const FpsRenderSettings *settings, float recoil_pitch, float recoil_yaw);
Mat4 fps_gpu_camera_matrix_snapshot(
    const FpsRenderSnapshot *game, float aspect, const FpsRenderSettings *settings, float recoil_pitch, float recoil_yaw);
ENGINE_NODISCARD EngineResult fps_gpu_draw_world(FpsGpuView *view, const FpsRenderSnapshot *game);
ENGINE_NODISCARD EngineResult fps_gpu_draw_weapon(FpsGpuView *view, const FpsRenderSnapshot *game);
ENGINE_NODISCARD EngineResult fps_gpu_draw_hud(FpsGpuView *view, const FpsRenderSnapshot *game);
ENGINE_NODISCARD EngineResult fps_gpu_draw_mesh(
    FpsGpuView *view,
    uint32_t slot,
    Mat4 model,
    uint32_t color);

#endif
