#ifndef RENDERER_PASSES_2D_CAMERA_CONTROLLER_2D_H
#define RENDERER_PASSES_2D_CAMERA_CONTROLLER_2D_H

#include <stdbool.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "math/transform3d.h"
#include "math/vec2.h"
#include "renderer/core/camera_defs.h"
#include "renderer/passes_2d/camera_controller_2d_defs.h"

typedef struct CameraBounds2D {
    bool enabled;
    Vec2 min_bounds;
    Vec2 max_bounds;
} CameraBounds2D;

typedef struct CameraController2D {
    Vec2 position;
    Vec2 target_position;
    Vec2 deadzone;
    float damping;
    bool pixel_snap;
    float pixels_per_unit;
    CameraBounds2D bounds;
    float ortho_size;
    float aspect_ratio;
    float trauma;
    float trauma_decay;
    float shake_seed;
} CameraController2D;

ENGINE_NODISCARD EngineResult camera_controller_2d_init(
    CameraController2D *controller,
    Vec2 initial_pos,
    float ortho_size,
    float aspect_ratio);

ENGINE_NODISCARD EngineResult camera_controller_2d_set_target(
    CameraController2D *controller,
    Vec2 target_pos);

ENGINE_NODISCARD EngineResult camera_controller_2d_set_deadzone(
    CameraController2D *controller,
    Vec2 deadzone);

ENGINE_NODISCARD EngineResult camera_controller_2d_set_bounds(
    CameraController2D *controller,
    Vec2 min_bounds,
    Vec2 max_bounds);

ENGINE_NODISCARD EngineResult camera_controller_2d_add_trauma(
    CameraController2D *controller,
    float trauma_amount);

ENGINE_NODISCARD EngineResult camera_controller_2d_update(
    CameraController2D *controller,
    float dt,
    Transform3D *out_transform,
    CameraComponent *out_camera);

#endif
