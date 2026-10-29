#include "renderer/passes_3d/camera_controller_3d.h"
#include <math.h>
#include <string.h>
#include "renderer/core/camera_system.h"

ENGINE_NODISCARD EngineResult camera_controller_3d_init(
    CameraController3D *controller,
    Vec3 initial_pos,
    float fov_y,
    float aspect_ratio)
{
    if (controller == NULL || fov_y <= PASSES_3D_FLOAT_ZERO || aspect_ratio <= PASSES_3D_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(controller, (int)PASSES_3D_U32_ZERO, sizeof(CameraController3D));
    controller->position = initial_pos;
    controller->target_position = initial_pos;
    controller->min_pitch = CAMERA_3D_MIN_PITCH;
    controller->max_pitch = CAMERA_3D_MAX_PITCH;
    controller->move_speed = CAMERA_3D_DEFAULT_MOVE_SPEED;
    controller->look_sensitivity = CAMERA_3D_DEFAULT_SENSITIVITY;
    controller->damping = CAMERA_3D_DEFAULT_DAMPING;
    controller->fov_y_degrees = fov_y;
    controller->aspect_ratio = aspect_ratio;
    controller->near_clip = CAMERA_3D_DEFAULT_NEAR;
    controller->far_clip = CAMERA_3D_DEFAULT_FAR;
    controller->trauma_decay = CAMERA_3D_TRAUMA_DECAY;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult camera_controller_3d_set_move_speed(
    CameraController3D *controller,
    float speed)
{
    if (controller == NULL || speed <= PASSES_3D_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    controller->move_speed = speed;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult camera_controller_3d_set_sensitivity(
    CameraController3D *controller,
    float sensitivity)
{
    if (controller == NULL || sensitivity <= PASSES_3D_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    controller->look_sensitivity = sensitivity;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult camera_controller_3d_set_pitch_limits(
    CameraController3D *controller,
    float min_pitch,
    float max_pitch)
{
    if (controller == NULL || min_pitch >= max_pitch) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    controller->min_pitch = min_pitch;
    controller->max_pitch = max_pitch;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult camera_controller_3d_rotate(
    CameraController3D *controller,
    float delta_pitch,
    float delta_yaw)
{
    if (controller == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    controller->pitch_degrees += delta_pitch * controller->look_sensitivity;
    if (controller->pitch_degrees > controller->max_pitch) {
        controller->pitch_degrees = controller->max_pitch;
    }
    if (controller->pitch_degrees < controller->min_pitch) {
        controller->pitch_degrees = controller->min_pitch;
    }

    controller->yaw_degrees += delta_yaw * controller->look_sensitivity;
    while (controller->yaw_degrees >= CAMERA_3D_YAW_WRAP) {
        controller->yaw_degrees -= CAMERA_3D_YAW_WRAP;
    }
    while (controller->yaw_degrees < PASSES_3D_FLOAT_ZERO) {
        controller->yaw_degrees += CAMERA_3D_YAW_WRAP;
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult camera_controller_3d_move_relative(
    CameraController3D *controller,
    Vec3 local_movement,
    float dt)
{
    if (controller == NULL || dt < PASSES_3D_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float yaw_rad = controller->yaw_degrees * CAMERA_3D_DEG_TO_RAD;
    Quat yaw_rot = quat_from_axis_angle(vec3_create(PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ZERO), yaw_rad);

    Vec3 world_move = quat_rotate_vec3(yaw_rot, local_movement);
    Vec3 scaled_move = vec3_scale(world_move, controller->move_speed * dt);
    controller->target_position = vec3_add(controller->target_position, scaled_move);
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult camera_controller_3d_set_fov(
    CameraController3D *controller,
    float fov_y)
{
    if (controller == NULL || fov_y < CAMERA_3D_MIN_FOV || fov_y > CAMERA_3D_MAX_FOV) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    controller->fov_y_degrees = fov_y;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult camera_controller_3d_add_trauma(
    CameraController3D *controller,
    float amount)
{
    if (controller == NULL || amount < PASSES_3D_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    controller->trauma += amount;
    if (controller->trauma > CAMERA_3D_MAX_TRAUMA) {
        controller->trauma = CAMERA_3D_MAX_TRAUMA;
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult camera_controller_3d_update(
    CameraController3D *controller,
    float dt,
    Transform3D *out_transform,
    CameraComponent *out_camera)
{
    if (controller == NULL || out_transform == NULL || out_camera == NULL || dt < PASSES_3D_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float t = dt * controller->damping;
    if (t > PASSES_3D_FLOAT_ONE) {
        t = PASSES_3D_FLOAT_ONE;
    }
    controller->position = vec3_lerp(controller->position, controller->target_position, t);

    Vec3 shake_offset = vec3_create(PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO);
    float shake_angle = PASSES_3D_FLOAT_ZERO;
    if (controller->trauma > PASSES_3D_FLOAT_ZERO) {
        float shake = controller->trauma * controller->trauma;
        controller->shake_seed += dt;
        shake_offset = vec3_create(
            (float)sin((double)controller->shake_seed * CAMERA_3D_SHAKE_FREQ_X) * CAMERA_3D_SHAKE_MAX_OFFSET * shake,
            (float)cos((double)controller->shake_seed * CAMERA_3D_SHAKE_FREQ_Y) * CAMERA_3D_SHAKE_MAX_OFFSET * shake,
            PASSES_3D_FLOAT_ZERO
        );
        shake_angle = (float)sin((double)controller->shake_seed * CAMERA_3D_SHAKE_FREQ_ROT) * CAMERA_3D_SHAKE_MAX_ANGLE * shake;
        controller->trauma -= controller->trauma_decay * dt;
        if (controller->trauma < PASSES_3D_FLOAT_ZERO) {
            controller->trauma = PASSES_3D_FLOAT_ZERO;
        }
    }

    float pitch_rad = (controller->pitch_degrees + shake_angle) * CAMERA_3D_DEG_TO_RAD;
    float yaw_rad = controller->yaw_degrees * CAMERA_3D_DEG_TO_RAD;
    Quat rot = quat_from_euler(pitch_rad, yaw_rad, PASSES_3D_FLOAT_ZERO);

    out_transform->position = vec3_add(controller->position, shake_offset);
    out_transform->rotation = rot;
    out_transform->scale = vec3_create(PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ONE);

    out_camera->projection_type = CAMERA_PROJECTION_PERSPECTIVE;
    out_camera->fov_y_degrees = controller->fov_y_degrees;
    out_camera->aspect_ratio = controller->aspect_ratio;
    out_camera->near_clip = controller->near_clip;
    out_camera->far_clip = controller->far_clip;
    out_camera->is_active = true;
    out_camera->priority = CAMERA_DEFAULT_PRIORITY;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult camera_controller_3d_unproject_ray(
    const CameraController3D *controller,
    Vec2 screen_pos,
    Vec2 screen_size,
    Ray3 *out_ray)
{
    if (controller == NULL || out_ray == NULL || screen_size.x <= PASSES_3D_FLOAT_ZERO || screen_size.y <= PASSES_3D_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float pitch_rad = controller->pitch_degrees * CAMERA_3D_DEG_TO_RAD;
    float yaw_rad = controller->yaw_degrees * CAMERA_3D_DEG_TO_RAD;
    Quat rot = quat_from_euler(pitch_rad, yaw_rad, PASSES_3D_FLOAT_ZERO);

    Transform3D trans = {
        .position = controller->position,
        .rotation = rot,
        .scale = vec3_create(PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ONE)
    };

    CameraComponent cam = {
        .projection_type = CAMERA_PROJECTION_PERSPECTIVE,
        .fov_y_degrees = controller->fov_y_degrees,
        .aspect_ratio = controller->aspect_ratio,
        .near_clip = controller->near_clip,
        .far_clip = controller->far_clip,
        .is_active = true
    };

    CameraFrameUniforms uniforms = {0};
    EngineResult res = camera_system_build_frame_uniforms(&trans, &cam, screen_size.x, screen_size.y, &uniforms);
    if (engine_result_is_error(res)) {
        return res;
    }
    return camera_unproject_screen_to_ray3(&uniforms, screen_pos, out_ray);
}
