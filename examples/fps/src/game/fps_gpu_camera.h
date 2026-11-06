#ifndef GAME_FPS_GPU_CAMERA_H
#define GAME_FPS_GPU_CAMERA_H
#include "game/fps_render_snapshot.h"
#include "game/fps_render_settings.h"

Mat4 fps_gpu_camera_matrix(const FpsPlayer *player, float aspect, const FpsRenderSettings *settings);
Mat4 fps_gpu_camera_matrix_recoil(
    const FpsPlayer *player, float aspect, const FpsRenderSettings *settings, float recoil_pitch, float recoil_yaw);
Mat4 fps_gpu_camera_matrix_from_pose(
    Vec3 eye, Quat orientation, float aspect, const FpsRenderSettings *settings, float recoil_pitch, float recoil_yaw);
Mat4 fps_gpu_camera_matrix_snapshot(
    const FpsRenderSnapshot *game, float aspect, const FpsRenderSettings *settings, float recoil_pitch, float recoil_yaw);

#endif
