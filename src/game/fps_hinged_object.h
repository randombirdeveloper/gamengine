#ifndef GAME_FPS_HINGED_OBJECT_H
#define GAME_FPS_HINGED_OBJECT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_hinged_object_defs.h"
#include "game/fps_hospital.h"
#include "math/aabb3.h"
#include "math/mat4.h"
#include "math/vec3.h"

typedef struct FpsHingeObstacle {
    Vec3 position;
    float radius;
} FpsHingeObstacle;

typedef struct FpsHingedObjectState {
    Vec3 parent_position;
    float parent_yaw_deg;
    Vec3 hinge_offset;
    Vec3 leaf_offset;
    Vec3 handle_offset;
    Vec3 leaf_dimensions;
    float closed_angle_deg;
    float open_angle_deg;
    float current_angle_deg;
    float target_angle_deg;
    float angular_speed_deg_per_sec;
    float max_substep_deg;
    float passable_angle_deg;
    int32_t open_direction;
    FpsHingeObstructionPolicy obstruction_policy;
    bool is_open;
    bool is_moving;
    bool obstructed;
} FpsHingedObjectState;

typedef struct FpsHingedPose {
    Mat4 parent_transform;
    Mat4 hinge_transform;
    Mat4 angle_transform;
    Mat4 inverse_hinge_transform;
    Mat4 leaf_transform;
    Mat4 world_transform;
    Mat4 model_matrix;
    AABB3 local_bounds;
    AABB3 world_bounds;
    Vec3 handle_world_position;
} FpsHingedPose;

ENGINE_NODISCARD EngineResult fps_hinged_object_init_default_door(
    FpsHingedObjectState *out_state,
    Vec3 door_position,
    float parent_yaw_deg,
    bool is_open);

ENGINE_NODISCARD EngineResult fps_hinged_object_from_door(
    const FpsHospitalDoor *door,
    bool along_x,
    float room_height,
    FpsHingedObjectState *out_state);

ENGINE_NODISCARD EngineResult fps_hinged_object_apply_to_door(
    const FpsHingedObjectState *state,
    FpsHospitalDoor *door);

ENGINE_NODISCARD EngineResult fps_hinged_object_from_prop(
    const FpsHospitalPropInstance *prop,
    FpsHingedObjectState *out_state);

ENGINE_NODISCARD EngineResult fps_hinged_object_apply_to_prop(
    const FpsHingedObjectState *state,
    FpsHospitalPropInstance *prop);

ENGINE_NODISCARD EngineResult fps_hinged_object_compute_pose(
    const FpsHingedObjectState *state,
    FpsHingedPose *out_pose);

bool fps_hinged_object_is_passable(
    const FpsHingedObjectState *state);

bool fps_hinged_object_door_is_passable(
    const FpsHospitalDoor *door);

bool fps_hinged_object_circle_overlaps_obb(
    Vec3 center,
    float radius,
    Mat4 world_transform,
    AABB3 local_bounds);

void fps_hinged_object_resolve_circle_obb(
    Vec3 *in_out_pos,
    float radius,
    Mat4 world_transform,
    AABB3 local_bounds);

bool fps_hinged_object_sweep_obb(
    Vec3 start,
    Vec3 delta,
    float radius,
    Mat4 world_transform,
    AABB3 local_bounds,
    double *in_out_fraction,
    Vec3 *out_normal);

ENGINE_NODISCARD EngineResult fps_hinged_object_step(
    FpsHingedObjectState *state,
    float delta_time,
    const FpsHingeObstacle *obstacles,
    size_t obstacle_count,
    uint32_t *in_out_nav_revision);

ENGINE_NODISCARD EngineResult fps_hinged_object_step_hospital(
    FpsHospital *hospital,
    float delta_time,
    const FpsHingeObstacle *obstacles,
    size_t obstacle_count);

#endif
