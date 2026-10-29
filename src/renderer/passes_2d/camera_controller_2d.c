#include "renderer/passes_2d/camera_controller_2d.h"
#include <math.h>
#include <string.h>
#include "renderer/core/camera_system.h"

ENGINE_NODISCARD EngineResult camera_controller_2d_init(
    CameraController2D *controller,
    Vec2 initial_pos,
    float ortho_size,
    float aspect_ratio)
{
    if (controller == NULL || ortho_size <= CAMERA_2D_FLOAT_ZERO || aspect_ratio <= CAMERA_2D_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(controller, (int)CAMERA_2D_FLOAT_ZERO, sizeof(CameraController2D));
    controller->position = initial_pos;
    controller->target_position = initial_pos;
    controller->deadzone = vec2_create(CAMERA_2D_DEFAULT_DEADZONE_X, CAMERA_2D_DEFAULT_DEADZONE_Y);
    controller->damping = CAMERA_2D_DEFAULT_DAMPING;
    controller->pixel_snap = false;
    controller->pixels_per_unit = CAMERA_2D_DEFAULT_PIXELS_PER_UNIT;
    controller->ortho_size = ortho_size;
    controller->aspect_ratio = aspect_ratio;
    controller->trauma_decay = CAMERA_2D_DEFAULT_TRAUMA_DECAY;
    controller->trauma = CAMERA_2D_FLOAT_ZERO;
    controller->shake_seed = CAMERA_2D_FLOAT_ZERO;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult camera_controller_2d_set_target(
    CameraController2D *controller,
    Vec2 target_pos)
{
    if (controller == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    controller->target_position = target_pos;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult camera_controller_2d_set_deadzone(
    CameraController2D *controller,
    Vec2 deadzone)
{
    if (controller == NULL || deadzone.x < CAMERA_2D_FLOAT_ZERO || deadzone.y < CAMERA_2D_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    controller->deadzone = deadzone;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult camera_controller_2d_set_bounds(
    CameraController2D *controller,
    Vec2 min_bounds,
    Vec2 max_bounds)
{
    if (controller == NULL || min_bounds.x >= max_bounds.x || min_bounds.y >= max_bounds.y) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    controller->bounds.enabled = true;
    controller->bounds.min_bounds = min_bounds;
    controller->bounds.max_bounds = max_bounds;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult camera_controller_2d_add_trauma(
    CameraController2D *controller,
    float trauma_amount)
{
    if (controller == NULL || trauma_amount <= CAMERA_2D_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    controller->trauma = fminf(controller->trauma + trauma_amount, CAMERA_2D_FLOAT_ONE);
    return ENGINE_RESULT_OK;
}

static Vec2 compute_desired_position(const CameraController2D *ctrl)
{
    Vec2 delta = vec2_sub(ctrl->target_position, ctrl->position);
    Vec2 desired = ctrl->position;

    if (delta.x > ctrl->deadzone.x) {
        desired.x = ctrl->target_position.x - ctrl->deadzone.x;
    } else if (delta.x < -ctrl->deadzone.x) {
        desired.x = ctrl->target_position.x + ctrl->deadzone.x;
    }

    if (delta.y > ctrl->deadzone.y) {
        desired.y = ctrl->target_position.y - ctrl->deadzone.y;
    } else if (delta.y < -ctrl->deadzone.y) {
        desired.y = ctrl->target_position.y + ctrl->deadzone.y;
    }

    return desired;
}

static Vec2 clamp_to_bounds(const CameraController2D *ctrl, Vec2 pos)
{
    if (!ctrl->bounds.enabled) return pos;

    float half_h = ctrl->ortho_size * CAMERA_2D_FLOAT_HALF;
    float half_w = half_h * ctrl->aspect_ratio;

    float min_x = ctrl->bounds.min_bounds.x + half_w;
    float max_x = ctrl->bounds.max_bounds.x - half_w;
    float min_y = ctrl->bounds.min_bounds.y + half_h;
    float max_y = ctrl->bounds.max_bounds.y - half_h;

    if (min_x > max_x) {
        pos.x = (ctrl->bounds.min_bounds.x + ctrl->bounds.max_bounds.x) * CAMERA_2D_FLOAT_HALF;
    } else {
        pos.x = fminf(fmaxf(pos.x, min_x), max_x);
    }

    if (min_y > max_y) {
        pos.y = (ctrl->bounds.min_bounds.y + ctrl->bounds.max_bounds.y) * CAMERA_2D_FLOAT_HALF;
    } else {
        pos.y = fminf(fmaxf(pos.y, min_y), max_y);
    }

    return pos;
}

ENGINE_NODISCARD EngineResult camera_controller_2d_update(
    CameraController2D *controller,
    float dt,
    Transform3D *out_transform,
    CameraComponent *out_camera)
{
    if (controller == NULL || out_transform == NULL || out_camera == NULL || dt <= CAMERA_2D_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    Vec2 desired = compute_desired_position(controller);
    float t = CAMERA_2D_FLOAT_ONE - expf(-controller->damping * dt);
    controller->position = vec2_lerp(controller->position, desired, t);

    Vec2 final_pos = clamp_to_bounds(controller, controller->position);
    controller->position = final_pos;

    if (controller->pixel_snap && controller->pixels_per_unit > CAMERA_2D_FLOAT_ZERO) {
        float ppu = controller->pixels_per_unit;
        final_pos.x = roundf(final_pos.x * ppu) / ppu;
        final_pos.y = roundf(final_pos.y * ppu) / ppu;
    }

    controller->trauma = fmaxf(controller->trauma - (controller->trauma_decay * dt), CAMERA_2D_FLOAT_ZERO);
    float shake = controller->trauma * controller->trauma;
    controller->shake_seed += dt * CAMERA_2D_SEED_STEP;

    float off_x = sinf(controller->shake_seed) * shake * CAMERA_2D_MAX_SHAKE_OFFSET_X;
    float off_y = cosf(controller->shake_seed * CAMERA_2D_NOISE_FREQ_Y) * shake * CAMERA_2D_MAX_SHAKE_OFFSET_Y;
    float rot_z = sinf(controller->shake_seed * CAMERA_2D_NOISE_FREQ_ROT) * shake * CAMERA_2D_MAX_SHAKE_ROTATION;

    Vec3 pos3 = vec3_create(final_pos.x + off_x, final_pos.y + off_y, CAMERA_2D_Z_DEPTH);
    Quat rot = quat_from_axis_angle(vec3_create(CAMERA_2D_FLOAT_ZERO, CAMERA_2D_FLOAT_ZERO, CAMERA_2D_FLOAT_ONE), rot_z);
    *out_transform = transform3d_create(pos3, rot, vec3_one());

    return camera_component_default_ortho(out_camera, controller->ortho_size, controller->aspect_ratio);
}
