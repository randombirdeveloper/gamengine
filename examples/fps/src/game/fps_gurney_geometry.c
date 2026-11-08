#include "game/fps_gurney_geometry.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_defs.h"
#include "game/fps_hinged_object.h"
#include "game/fps_surface_query.h"
#include "math/quat.h"
#include "math/scalar_ops.h"

static bool tuning_valid(const FpsGurneyGeometryTuning *tuning)
{
    return tuning != NULL && isfinite(tuning->bed_bottom_ratio) &&
        isfinite(tuning->bed_thickness_ratio) && isfinite(tuning->chassis_height_ratio) &&
        isfinite(tuning->wheel_radius_ratio) && isfinite(tuning->hide_clearance) &&
        tuning->bed_bottom_ratio > FPS_F32_ZERO && tuning->bed_bottom_ratio < FPS_F32_ONE &&
        tuning->bed_thickness_ratio > FPS_F32_ZERO && tuning->bed_thickness_ratio < FPS_F32_ONE &&
        tuning->chassis_height_ratio > FPS_F32_ZERO &&
        tuning->chassis_height_ratio < tuning->bed_bottom_ratio &&
        tuning->wheel_radius_ratio > FPS_F32_ZERO && tuning->wheel_radius_ratio < FPS_F32_HALF &&
        tuning->hide_clearance >= FPS_F32_ZERO;
}

static bool prop_valid(const FpsHospitalPropInstance *prop)
{
    return prop != NULL && isfinite(prop->position.x) && isfinite(prop->position.y) &&
        isfinite(prop->position.z) && isfinite(prop->yaw_degrees) &&
        isfinite(prop->dimensions.x) && isfinite(prop->dimensions.y) && isfinite(prop->dimensions.z) &&
        isfinite(prop->scale.x) && isfinite(prop->scale.y) && isfinite(prop->scale.z) &&
        prop->dimensions.x > FPS_F32_ZERO && prop->dimensions.y > FPS_F32_ZERO &&
        prop->dimensions.z > FPS_F32_ZERO && prop->scale.x > FPS_F32_ZERO &&
        prop->scale.y > FPS_F32_ZERO && prop->scale.z > FPS_F32_ZERO;
}

static AABB3 wheel_bounds(Vec3 center, float radius)
{
    Vec3 extents = vec3_create(radius, radius, radius);
    return aabb3_from_center_extents(center, extents);
}

static bool own_surface(const FpsWorldSurface *surface, uint32_t prop_index)
{
    return surface->kind == FPS_SURFACE_PROP && surface->receiver.index == prop_index;
}

static EngineResult query_surfaces(
    const FpsHospital *hospital,
    const FpsHospitalPropInstance *prop,
    FpsSurfaceList *out_surfaces)
{
    if (prop->room_index >= FPS_HOSPITAL_ROOM_COUNT) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    return fps_surface_query_room(hospital, prop->room_index, out_surfaces);
}

EngineResult fps_gurney_geometry_build(
    const FpsHospitalPropInstance *prop,
    const FpsGurneyGeometryTuning *tuning,
    FpsGurneyGeometry *out_geometry)
{
    if (!prop_valid(prop) || !tuning_valid(tuning) || out_geometry == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Vec3 dimensions = vec3_create(prop->dimensions.x * prop->scale.x,
        prop->dimensions.y * prop->scale.y, prop->dimensions.z * prop->scale.z);
    float half_x = dimensions.x * FPS_F32_HALF;
    float half_z = dimensions.z * FPS_F32_HALF;
    float bed_bottom = dimensions.y * tuning->bed_bottom_ratio;
    float bed_top = math_min_f32(bed_bottom + dimensions.y * tuning->bed_thickness_ratio, dimensions.y);
    float chassis_top = dimensions.y * tuning->chassis_height_ratio;
    float wheel_radius = math_min_f32(dimensions.x, dimensions.z) * tuning->wheel_radius_ratio;
    float inset_x = half_x - wheel_radius;
    float inset_z = half_z - wheel_radius;
    float hide_bottom = chassis_top + tuning->hide_clearance;
    float hide_top = bed_bottom - tuning->hide_clearance;
    float hide_half_x = half_x - tuning->hide_clearance;
    float hide_half_z = half_z - tuning->hide_clearance;
    if (hide_top <= hide_bottom || hide_half_x <= FPS_F32_ZERO || hide_half_z <= FPS_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsGurneyGeometry geometry = {0};
    Quat rotation = quat_from_euler(FPS_F32_ZERO, math_deg_to_rad_f32(prop->yaw_degrees), FPS_F32_ZERO);
    geometry.world_transform = mat4_from_trs(prop->position, rotation, vec3_one());
    geometry.bed_local_bounds = aabb3_create(vec3_create(-half_x, bed_bottom, -half_z), vec3_create(half_x, bed_top, half_z));
    geometry.chassis_local_bounds = aabb3_create(vec3_create(-half_x, FPS_F32_ZERO, -half_z), vec3_create(half_x, chassis_top, half_z));
    geometry.hide_local_bounds = aabb3_create(vec3_create(-hide_half_x, hide_bottom, -hide_half_z), vec3_create(hide_half_x, hide_top, hide_half_z));
    geometry.wheel_local_bounds[FPS_GURNEY_GEOMETRY_WHEEL_FRONT_LEFT] = wheel_bounds(vec3_create(inset_x, wheel_radius, inset_z), wheel_radius);
    geometry.wheel_local_bounds[FPS_GURNEY_GEOMETRY_WHEEL_FRONT_RIGHT] = wheel_bounds(vec3_create(-inset_x, wheel_radius, inset_z), wheel_radius);
    geometry.wheel_local_bounds[FPS_GURNEY_GEOMETRY_WHEEL_REAR_LEFT] = wheel_bounds(vec3_create(inset_x, wheel_radius, -inset_z), wheel_radius);
    geometry.wheel_local_bounds[FPS_GURNEY_GEOMETRY_WHEEL_REAR_RIGHT] = wheel_bounds(vec3_create(-inset_x, wheel_radius, -inset_z), wheel_radius);
    geometry.world_bounds = aabb3_transform(geometry.bed_local_bounds, geometry.world_transform);
    geometry.world_bounds = aabb3_merge(geometry.world_bounds, aabb3_transform(geometry.chassis_local_bounds, geometry.world_transform));
    geometry.sweep_radius = sqrtf(half_x * half_x + half_z * half_z);
    *out_geometry = geometry;
    return ENGINE_RESULT_OK;
}

EngineResult fps_gurney_geometry_tuning_validate(const FpsGurneyGeometryTuning *tuning)
{
    if (tuning == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    return tuning_valid(tuning) ? ENGINE_RESULT_OK : ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
}

EngineResult fps_gurney_geometry_resolve_movement(
    const FpsHospital *hospital,
    uint32_t prop_index,
    const FpsGurneyGeometryTuning *tuning,
    Vec3 desired_position,
    Vec3 *out_position,
    bool *out_blocked)
{
    if (hospital == NULL || prop_index >= hospital->prop_instance_count || out_position == NULL ||
        out_blocked == NULL || !isfinite(desired_position.x) || !isfinite(desired_position.y) ||
        !isfinite(desired_position.z)) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    const FpsHospitalPropInstance *prop = &hospital->prop_instances[prop_index];
    FpsGurneyGeometry geometry = {0};
    EngineResult status = fps_gurney_geometry_build(prop, tuning, &geometry);
    if (status != ENGINE_RESULT_OK) { return status; }
    FpsSurfaceList surfaces = {0};
    status = query_surfaces(hospital, prop, &surfaces);
    if (status != ENGINE_RESULT_OK) { return status; }
    Vec3 delta = vec3_sub(desired_position, prop->position);
    delta.y = FPS_F32_ZERO;
    double fraction = FPS_GURNEY_GEOMETRY_FRACTION_ONE;
    Vec3 normal = vec3_zero();
    for (size_t index = SIZE_ZERO; index < surfaces.count; index += SIZE_ONE) {
        const FpsWorldSurface *surface = &surfaces.entries[index];
        if ((surface->collision_mask & FPS_SURFACE_BLOCK_MOVE) == FPS_U32_ZERO || own_surface(surface, prop_index)) { continue; }
        (void)fps_hinged_object_sweep_obb(prop->position, delta, geometry.sweep_radius,
            surface->transform, surface->local_bounds, &fraction, &normal);
    }
    *out_position = vec3_add(prop->position, vec3_scale(delta, (float)fraction));
    out_position->y = desired_position.y;
    *out_blocked = fraction < FPS_GURNEY_GEOMETRY_FRACTION_ONE;
    return ENGINE_RESULT_OK;
}

EngineResult fps_gurney_geometry_pose_clear(
    const FpsHospital *hospital,
    uint32_t prop_index,
    const FpsGurneyGeometryTuning *tuning,
    bool *out_clear)
{
    if (hospital == NULL || prop_index >= hospital->prop_instance_count || out_clear == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    const FpsHospitalPropInstance *prop = &hospital->prop_instances[prop_index];
    FpsGurneyGeometry geometry = {0};
    EngineResult status = fps_gurney_geometry_build(prop, tuning, &geometry);
    if (status != ENGINE_RESULT_OK) { return status; }
    FpsSurfaceList surfaces = {0};
    status = query_surfaces(hospital, prop, &surfaces);
    if (status != ENGINE_RESULT_OK) { return status; }
    *out_clear = true;
    for (size_t index = SIZE_ZERO; index < surfaces.count; index += SIZE_ONE) {
        const FpsWorldSurface *surface = &surfaces.entries[index];
        if ((surface->collision_mask & FPS_SURFACE_BLOCK_MOVE) == FPS_U32_ZERO || own_surface(surface, prop_index)) { continue; }
        if (fps_hinged_object_circle_overlaps_obb(prop->position, geometry.sweep_radius,
            surface->transform, surface->local_bounds)) { *out_clear = false; break; }
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_gurney_geometry_try_rotate(
    FpsHospital *hospital,
    uint32_t prop_index,
    const FpsGurneyGeometryTuning *tuning,
    float yaw_delta_degrees,
    bool *out_rotated)
{
    if (hospital == NULL || prop_index >= hospital->prop_instance_count ||
        !isfinite(yaw_delta_degrees) || out_rotated == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsHospitalPropInstance *prop = &hospital->prop_instances[prop_index];
    float previous_yaw = prop->yaw_degrees;
    Quat previous_rotation = prop->rotation;
    prop->yaw_degrees += yaw_delta_degrees;
    prop->rotation = quat_from_euler(
        FPS_F32_ZERO, math_deg_to_rad_f32(prop->yaw_degrees), FPS_F32_ZERO);
    bool clear = false;
    EngineResult status = fps_gurney_geometry_pose_clear(hospital, prop_index, tuning, &clear);
    if (status != ENGINE_RESULT_OK || !clear) {
        prop->yaw_degrees = previous_yaw;
        prop->rotation = previous_rotation;
    }
    *out_rotated = status == ENGINE_RESULT_OK && clear;
    return status;
}

EngineResult fps_gurney_geometry_hide_position(
    const FpsHospitalPropInstance *prop,
    const FpsGurneyGeometryTuning *tuning,
    Vec3 *out_position)
{
    if (out_position == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    FpsGurneyGeometry geometry = {0};
    EngineResult status = fps_gurney_geometry_build(prop, tuning, &geometry);
    if (status != ENGINE_RESULT_OK) { return status; }
    *out_position = mat4_transform_vec3(geometry.world_transform, aabb3_center(geometry.hide_local_bounds));
    return ENGINE_RESULT_OK;
}
