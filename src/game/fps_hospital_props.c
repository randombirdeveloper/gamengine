#include "game/fps_hospital_props.h"
#include <math.h>
#include "math/quat.h"
#include "math/scalar_ops.h"

EngineResult fps_hospital_prop_geometry(
    const FpsHospital *hospital, uint32_t room, uint32_t kind, Mat4 *out_model, AABB3 *out_bounds)
{
    if (hospital == NULL || out_model == NULL || out_bounds == NULL || !hospital->has_props ||
        room >= FPS_HOSPITAL_ROOM_COUNT || kind >= FPS_HOSPITAL_PROP_KIND_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    const FpsHospitalPropProfile *profile = &hospital->props[kind];
    Vec4 placement = profile->placement;
    Vec3 size = profile->dimensions;
    if (!isfinite(placement.x) || !isfinite(placement.y) || !isfinite(placement.z) || !isfinite(placement.w) ||
        !isfinite(size.x) || !isfinite(size.y) || !isfinite(size.z) || placement.w <= FPS_F32_ZERO ||
        size.x <= FPS_F32_ZERO || size.y <= FPS_F32_ZERO || size.z <= FPS_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Vec3 position = hospital->rooms[room].center;
    position.x += placement.x;
    position.z += placement.y;
    *out_model = mat4_from_trs(position, quat_from_euler(FPS_F32_ZERO, math_deg_to_rad_f32(placement.z), FPS_F32_ZERO),
        vec3_create(placement.w, placement.w, placement.w));
    AABB3 local = aabb3_create(vec3_create(-size.x * FPS_F32_HALF, FPS_F32_ZERO, -size.z * FPS_F32_HALF),
        vec3_create(size.x * FPS_F32_HALF, size.y, size.z * FPS_F32_HALF));
    *out_bounds = aabb3_transform(local, *out_model);
    return ENGINE_RESULT_OK;
}

EngineResult fps_hospital_prop_instance_geometry(
    const FpsHospitalPropInstance *instance, Mat4 *out_model, AABB3 *out_bounds)
{
    if (instance == NULL || out_model == NULL || out_bounds == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Vec3 pos = instance->position;
    Vec3 scale = instance->scale;
    Vec3 size = instance->dimensions;
    if (!isfinite(pos.x) || !isfinite(pos.y) || !isfinite(pos.z) || !isfinite(instance->yaw_degrees) ||
        !isfinite(scale.x) || !isfinite(scale.y) || !isfinite(scale.z) ||
        !isfinite(size.x) || !isfinite(size.y) || !isfinite(size.z) ||
        scale.x <= FPS_F32_ZERO || scale.y <= FPS_F32_ZERO || scale.z <= FPS_F32_ZERO ||
        size.x <= FPS_F32_ZERO || size.y <= FPS_F32_ZERO || size.z <= FPS_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_model = mat4_from_trs(
        pos, quat_from_euler(FPS_F32_ZERO, math_deg_to_rad_f32(instance->yaw_degrees), FPS_F32_ZERO), scale);
    AABB3 local = aabb3_create(vec3_create(-size.x * FPS_F32_HALF, FPS_F32_ZERO, -size.z * FPS_F32_HALF),
        vec3_create(size.x * FPS_F32_HALF, size.y, size.z * FPS_F32_HALF));
    *out_bounds = aabb3_transform(local, *out_model);
    return ENGINE_RESULT_OK;
}
