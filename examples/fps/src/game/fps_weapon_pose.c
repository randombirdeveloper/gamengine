#include "game/fps_weapon_pose.h"
#include <math.h>
#include "game/fps_hand_interaction_defs.h"
#include "game/fps_viewmodel_ads.h"
#include "game/fps_viewmodel_anim.h"
#include "game/fps_weapon_inspect.h"
#include "math/quat.h"
#include "math/scalar_ops.h"

EngineResult fps_weapon_pose_resolve(const FpsWeaponPoseRequest *request, FpsWeaponPose *out_pose)
{
    if (request == NULL || request->player == NULL || request->weapons == NULL || out_pose == NULL ||
        request->weapons->active_slot >= FPS_WEAPON_COUNT || !isfinite(request->elapsed_seconds)) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    const FpsWeaponInventory *weapons = request->weapons;
    const FpsPlayer *player = request->player;
    const FpsRenderSettings *settings = &weapons->settings.presentation;
    const FpsViewmodelProfile *profile = &settings->weapons[weapons->active_slot];
    const FpsWeaponProfile *weapon = &weapons->settings.weapons[weapons->active_slot];
    if (!isfinite(profile->scale) || profile->scale <= FPS_F32_ZERO || !isfinite(player->yaw_degrees) ||
        !isfinite(player->pitch_degrees) || !isfinite(weapons->recoil_kick)) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    Quat camera_rotation = quat_identity();
    if (quat_length_sq(request->camera_orientation) > MATH_EPSILON_F32) {
        camera_rotation = quat_normalize(request->camera_orientation);
    } else {
        float yaw = math_deg_to_rad_f32(player->yaw_degrees);
        float pitch = math_deg_to_rad_f32(player->pitch_degrees);
        camera_rotation = quat_from_euler(pitch, yaw, FPS_F32_ZERO);
    }
    Vec4 motion = settings->viewmodel_motion;
    float recoil = math_clamp_f32(weapons->recoil_kick * motion.z, FPS_F32_ZERO, FPS_F32_HALF);
    Vec3 weapon_vm_offset = vec3_zero();
    Quat weapon_vm_rotation = quat_identity();
    Vec3 arms_vm_offset = vec3_zero();
    Quat arms_vm_rotation = quat_identity();
    engine_result_ignore(fps_viewmodel_anim_get_transforms(&weapons->vm_anim,
        &weapon_vm_offset, &weapon_vm_rotation, &arms_vm_offset, &arms_vm_rotation));
    if (fps_weapon_inspect_is_inspecting(&weapons->inspect)) {
        Vec3 inspect_offset = vec3_zero();
        Quat inspect_rot = quat_identity();
        if (fps_weapon_inspect_get_pose(&weapons->inspect, &inspect_offset, &inspect_rot) == ENGINE_RESULT_OK) {
            weapon_vm_offset = vec3_add(weapon_vm_offset, inspect_offset);
            weapon_vm_rotation = quat_mul(weapon_vm_rotation, inspect_rot);
        }
    }
    Vec3 base_offset = profile->offset;
    if (weapons->aim.blend > FPS_F32_ZERO) {
        engine_result_ignore(fps_viewmodel_ads_offset(
            weapons->active_slot, weapons->aim.blend, weapons->active_slot == FPS_WEAPON_SNIPER,
            profile->offset, vec3_zero(), profile->scale, &base_offset));
    }
    Quat base_rotation = quat_mul(camera_rotation, quat_from_euler(-recoil, FPS_F32_ZERO, FPS_F32_ZERO));
    Quat weapon_rotation = quat_mul(base_rotation, weapon_vm_rotation);
    Quat arms_rotation = quat_mul(base_rotation, arms_vm_rotation);
    float lower = math_clamp_f32(request->lower_weight, FPS_F32_ZERO, FPS_F32_ONE);
    if (lower > FPS_F32_ZERO) {
        Quat lower_rot = quat_from_euler(math_deg_to_rad_f32(FPS_HAND_LOWER_WEAPON_PITCH_DEG * lower), FPS_F32_ZERO, FPS_F32_ZERO);
        weapon_rotation = quat_mul(weapon_rotation, lower_rot);
        arms_rotation = quat_mul(arms_rotation, lower_rot);
    }
    Vec3 eye = player->position;
    eye.y += player->current_eye_height;
    Vec3 movement = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, -recoil);
    if (player->is_moving) {
        movement.x = sinf(request->elapsed_seconds * motion.x) * motion.y;
        movement.y = fabsf(cosf(request->elapsed_seconds * motion.x)) * motion.y;
    }
    if (lower > FPS_F32_ZERO) {
        movement.y += FPS_HAND_LOWER_WEAPON_Y * lower;
        movement.z += FPS_HAND_LOWER_WEAPON_Z * lower;
    }
    eye = vec3_add(eye, quat_rotate_vec3(camera_rotation, movement));
    FpsWeaponPose pose = {0};
    Vec3 arms_grip_pos = vec3_add(eye, quat_rotate_vec3(camera_rotation, vec3_add(base_offset, arms_vm_offset)));
    Vec3 arms_position = vec3_sub(arms_grip_pos, quat_rotate_vec3(arms_rotation, base_offset));
    pose.arms = mat4_from_trs(arms_position, arms_rotation, vec3_create(FPS_F32_ONE, FPS_F32_ONE, FPS_F32_ONE));
    Vec3 weapon_grip_pos = vec3_add(eye, quat_rotate_vec3(camera_rotation, vec3_add(base_offset, weapon_vm_offset)));
    Quat asset_rotation = quat_from_euler(math_deg_to_rad_f32(profile->rotation_degrees.x),
        math_deg_to_rad_f32(profile->rotation_degrees.y), math_deg_to_rad_f32(profile->rotation_degrees.z));
    Quat model_rotation = quat_mul(weapon_rotation, asset_rotation);
    Vec3 position = vec3_sub(weapon_grip_pos, quat_rotate_vec3(model_rotation, vec3_scale(weapon->grip_socket, profile->scale)));
    pose.model = mat4_from_trs(position, model_rotation,
        vec3_create(profile->scale, profile->scale, profile->scale));
    pose.muzzle = mat4_transform_vec3(pose.model, weapon->muzzle_offset);
    pose.grip = mat4_transform_vec3(pose.model, weapon->grip_socket);
    pose.magwell = mat4_transform_vec3(pose.model, weapon->magwell_socket);
    *out_pose = pose;
    return ENGINE_RESULT_OK;
}
