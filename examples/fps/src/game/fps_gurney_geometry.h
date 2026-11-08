#ifndef GAME_FPS_GURNEY_GEOMETRY_H
#define GAME_FPS_GURNEY_GEOMETRY_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_gurney_geometry_defs.h"
#include "game/fps_hospital.h"
#include "math/aabb3.h"
#include "math/mat4.h"

typedef struct FpsGurneyGeometryTuning {
    float bed_bottom_ratio;
    float bed_thickness_ratio;
    float chassis_height_ratio;
    float wheel_radius_ratio;
    float hide_clearance;
} FpsGurneyGeometryTuning;

typedef struct FpsGurneyGeometry {
    Mat4 world_transform;
    AABB3 bed_local_bounds;
    AABB3 chassis_local_bounds;
    AABB3 hide_local_bounds;
    AABB3 wheel_local_bounds[FPS_GURNEY_GEOMETRY_WHEEL_COUNT];
    AABB3 world_bounds;
    float sweep_radius;
} FpsGurneyGeometry;

ENGINE_NODISCARD EngineResult fps_gurney_geometry_tuning_validate(
    const FpsGurneyGeometryTuning *tuning);

ENGINE_NODISCARD EngineResult fps_gurney_geometry_build(
    const FpsHospitalPropInstance *prop,
    const FpsGurneyGeometryTuning *tuning,
    FpsGurneyGeometry *out_geometry);

ENGINE_NODISCARD EngineResult fps_gurney_geometry_resolve_movement(
    const FpsHospital *hospital,
    uint32_t prop_index,
    const FpsGurneyGeometryTuning *tuning,
    Vec3 desired_position,
    Vec3 *out_position,
    bool *out_blocked);

ENGINE_NODISCARD EngineResult fps_gurney_geometry_pose_clear(
    const FpsHospital *hospital,
    uint32_t prop_index,
    const FpsGurneyGeometryTuning *tuning,
    bool *out_clear);

ENGINE_NODISCARD EngineResult fps_gurney_geometry_try_rotate(
    FpsHospital *hospital,
    uint32_t prop_index,
    const FpsGurneyGeometryTuning *tuning,
    float yaw_delta_degrees,
    bool *out_rotated);

ENGINE_NODISCARD EngineResult fps_gurney_geometry_hide_position(
    const FpsHospitalPropInstance *prop,
    const FpsGurneyGeometryTuning *tuning,
    Vec3 *out_position);

#endif
