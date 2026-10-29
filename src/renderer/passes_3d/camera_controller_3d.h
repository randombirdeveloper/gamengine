#ifndef RENDERER_PASSES_3D_CAMERA_CONTROLLER_3D_H
#define RENDERER_PASSES_3D_CAMERA_CONTROLLER_3D_H

#include <stdbool.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "math/ray3.h"
#include "math/transform3d.h"
#include "math/vec2.h"
#include "math/vec3.h"
#include "renderer/core/camera_defs.h"
#include "renderer/passes_3d/passes_3d_defs.h"

typedef struct CameraController3D {
    Vec3 position;
    Vec3 target_position;
    float pitch_degrees;
    float yaw_degrees;
    float min_pitch;
    float max_pitch;
    float move_speed;
    float look_sensitivity;
    float damping;
    float fov_y_degrees;
    float aspect_ratio;
    float near_clip;
    float far_clip;
    float trauma;
    float trauma_decay;
    float shake_seed;
} CameraController3D;

ENGINE_NODISCARD EngineResult camera_controller_3d_init(
    CameraController3D *controller,
    Vec3 initial_pos,
    float fov_y,
    float aspect_ratio);

ENGINE_NODISCARD EngineResult camera_controller_3d_set_move_speed(
    CameraController3D *controller,
    float speed);

ENGINE_NODISCARD EngineResult camera_controller_3d_set_sensitivity(
    CameraController3D *controller,
    float sensitivity);

ENGINE_NODISCARD EngineResult camera_controller_3d_set_pitch_limits(
    CameraController3D *controller,
    float min_pitch,
    float max_pitch);

ENGINE_NODISCARD EngineResult camera_controller_3d_rotate(
    CameraController3D *controller,
    float delta_pitch,
    float delta_yaw);

ENGINE_NODISCARD EngineResult camera_controller_3d_move_relative(
    CameraController3D *controller,
    Vec3 local_movement,
    float dt);

ENGINE_NODISCARD EngineResult camera_controller_3d_set_fov(
    CameraController3D *controller,
    float fov_y);

ENGINE_NODISCARD EngineResult camera_controller_3d_add_trauma(
    CameraController3D *controller,
    float amount);

ENGINE_NODISCARD EngineResult camera_controller_3d_update(
    CameraController3D *controller,
    float dt,
    Transform3D *out_transform,
    CameraComponent *out_camera);

ENGINE_NODISCARD EngineResult camera_controller_3d_unproject_ray(
    const CameraController3D *controller,
    Vec2 screen_pos,
    Vec2 screen_size,
    Ray3 *out_ray);

#endif
