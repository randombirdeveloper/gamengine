#include "game/fps_gpu_camera.h"
#include "core/core_defs.h"
#include "game/fps_aim.h"
#include "game/fps_aim_optics.h"
#include "math/scalar_ops.h"

Mat4 fps_gpu_camera_matrix(const FpsPlayer *player, float aspect, const FpsRenderSettings *settings)
{
    return fps_gpu_camera_matrix_recoil(player, aspect, settings, FPS_F32_ZERO, FPS_F32_ZERO);
}

Mat4 fps_gpu_camera_matrix_from_pose(
    Vec3 eye, Quat orientation, float aspect, const FpsRenderSettings *settings, float recoil_pitch, float recoil_yaw)
{
    Quat recoil_q = quat_from_euler(math_deg_to_rad_f32(recoil_pitch), math_deg_to_rad_f32(recoil_yaw), FPS_F32_ZERO);
    Quat final_orientation = quat_normalize(quat_mul(orientation, recoil_q));
    Vec3 forward = quat_rotate_vec3(final_orientation, vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE));
    Vec3 up = quat_rotate_vec3(final_orientation, vec3_create(FPS_F32_ZERO, FPS_F32_ONE, FPS_F32_ZERO));
    Mat4 camera = mat4_look_at_rh(eye, vec3_add(eye, forward), up);
    Mat4 projection = mat4_perspective_rh_zo(math_deg_to_rad_f32(settings->fov_degrees), aspect,
        settings->near_plane, settings->far_plane);
    projection.m[MAT4_IDX_0] = -projection.m[MAT4_IDX_0];
    return mat4_mul(projection, camera);
}

Mat4 fps_gpu_camera_matrix_snapshot(
    const FpsRenderSnapshot *game, float aspect, const FpsRenderSettings *settings, float recoil_pitch, float recoil_yaw)
{
    Vec3 eye = game->player.position;
    eye.y += game->player.current_eye_height;
    Quat ori = game->camera_orientation;
    if (quat_length_sq(ori) < FPS_F32_HALF) {
        float yr = math_deg_to_rad_f32(game->player.yaw_degrees);
        float pr = math_deg_to_rad_f32(game->player.pitch_degrees);
        ori = quat_from_euler(pr, yr, FPS_F32_ZERO);
    }
    FpsRenderSettings eff = *settings;
    if (fps_binoculars_is_active(&game->binoculars)) {
        float magnification = math_lerp_f32(FPS_F32_ONE, game->binoculars.zoom_factor, game->binoculars.raise_blend);
        eff.fov_degrees = fps_aim_optics_effective_fov(settings->fov_degrees, magnification);
    } else if (game->weapons.aim.blend > FLOAT_ZERO) {
        FpsAimWeaponScope scope = (FpsAimWeaponScope)CORE_ZERO_INIT;
        engine_result_ignore(fps_aim_get_default_weapon_scope(game->weapons.active_slot, &scope));
        float mag = fps_aim_optics_magnification(&game->weapons.aim, &scope);
        eff.fov_degrees = fps_aim_optics_effective_fov(settings->fov_degrees, mag);
    }
    return fps_gpu_camera_matrix_from_pose(eye, ori, aspect, &eff, recoil_pitch, recoil_yaw);
}

Mat4 fps_gpu_camera_matrix_recoil(
    const FpsPlayer *player, float aspect, const FpsRenderSettings *settings, float recoil_pitch, float recoil_yaw)
{
    Vec3 eye = player->position;
    eye.y += player->current_eye_height;
    float yr = math_deg_to_rad_f32(player->yaw_degrees);
    float pr = math_deg_to_rad_f32(player->pitch_degrees);
    Quat ori = quat_from_euler(pr, yr, FPS_F32_ZERO);
    return fps_gpu_camera_matrix_from_pose(eye, ori, aspect, settings, recoil_pitch, recoil_yaw);
}

