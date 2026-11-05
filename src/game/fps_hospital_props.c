#include "game/fps_hospital_props.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_hinged_object_defs.h"
#include "game/fps_scene_bindings.h"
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
    Quat rot = (quat_length_sq(instance->rotation) > MATH_EPSILON_F32) ? instance->rotation :
        quat_from_euler(FPS_F32_ZERO, math_deg_to_rad_f32(instance->yaw_degrees), FPS_F32_ZERO);
    *out_model = mat4_from_trs(pos, rot, scale);
    AABB3 local = aabb3_create(vec3_create(-size.x * FPS_F32_HALF, FPS_F32_ZERO, -size.z * FPS_F32_HALF),
        vec3_create(size.x * FPS_F32_HALF, size.y, size.z * FPS_F32_HALF));
    *out_bounds = aabb3_transform(local, *out_model);
    return ENGINE_RESULT_OK;
}

EngineResult fps_hospital_prop_init_fridge(
    FpsHospitalPropInstance *out_instance, uint32_t room_index, Vec3 position, float yaw_degrees)
{
    if (out_instance == NULL || room_index >= FPS_HOSPITAL_ROOM_COUNT ||
        !isfinite(position.x) || !isfinite(position.y) || !isfinite(position.z) || !isfinite(yaw_degrees)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsHospitalPropInstance inst = {0};
    inst.generation = FPS_U32_ONE;
    inst.room_index = room_index;
    inst.model_kind = FPS_HOSPITAL_PROP_FRIDGE;
    inst.role_id = FPS_INTERACTABLE_ROLE_FRIDGE;
    inst.profile_id = FPS_INTERACT_PROFILE_MEDICAL_FRIDGE;
    inst.asset_id = FPS_INTERACT_ASSET_FRIDGE;
    inst.socket_id = FPS_INTERACT_SOCKET_FRIDGE_HANDLE;
    inst.position = position;
    inst.yaw_degrees = yaw_degrees;
    inst.scale = vec3_create(FPS_F32_ONE, FPS_F32_ONE, FPS_F32_ONE);
    inst.dimensions = vec3_create(FPS_FRIDGE_DEFAULT_DIM_X, FPS_FRIDGE_DEFAULT_DIM_Y, FPS_FRIDGE_DEFAULT_DIM_Z);
    inst.hinge_offset = vec3_create(FPS_FRIDGE_HINGE_OFFSET_X, FPS_F32_ZERO, FPS_F32_ZERO);
    inst.handle_offset = vec3_create(FPS_FRIDGE_HANDLE_OFFSET_X, FPS_F32_ZERO, FPS_FRIDGE_HANDLE_OFFSET_Z);
    inst.leaf_dimensions = vec3_create(FPS_FRIDGE_LEAF_DIM_X, FPS_FRIDGE_LEAF_DIM_Y, FPS_FRIDGE_LEAF_DIM_Z);
    inst.open_angle_deg = FPS_FRIDGE_OPEN_ANGLE_DEG;
    inst.open_direction = FPS_HINGE_DIR_NEGATIVE;
    inst.obstruction_policy = (uint32_t)FPS_HINGE_OBSTRUCT_STOP;
    inst.has_hinge_state = true;
    inst.has_explicit_angle = true;
    *out_instance = inst;
    return ENGINE_RESULT_OK;
}

EngineResult fps_hospital_prop_fridge_body_geometry(
    const FpsHospitalPropInstance *instance, Mat4 *out_model, AABB3 *out_local_bounds, AABB3 *out_world_bounds)
{
    if (instance == NULL || out_model == NULL || out_local_bounds == NULL || out_world_bounds == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    AABB3 full_bounds = {0};
    EngineResult status = fps_hospital_prop_instance_geometry(instance, out_model, &full_bounds);
    if (status != ENGINE_RESULT_OK) { return status; }
    float leaf_z = (instance->has_hinge_state && instance->leaf_dimensions.z > FPS_F32_ZERO) ?
        instance->leaf_dimensions.z : FPS_FRIDGE_LEAF_DIM_Z;
    Vec3 size = instance->dimensions;
    float max_z = math_max_f32(-size.z * FPS_F32_HALF + MATH_EPSILON_F32, size.z * FPS_F32_HALF - leaf_z);
    *out_local_bounds = aabb3_create(
        vec3_create(-size.x * FPS_F32_HALF, FPS_F32_ZERO, -size.z * FPS_F32_HALF),
        vec3_create(size.x * FPS_F32_HALF, size.y, max_z));
    *out_world_bounds = aabb3_transform(*out_local_bounds, *out_model);
    return ENGINE_RESULT_OK;
}

EngineResult fps_hospital_prop_init_reed_wall(
    FpsHospitalPropInstance *out_instance, uint32_t room_index, Vec3 position, float yaw_degrees)
{
    if (out_instance == NULL || room_index >= FPS_HOSPITAL_ROOM_COUNT ||
        !isfinite(position.x) || !isfinite(position.y) || !isfinite(position.z) || !isfinite(yaw_degrees)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsHospitalPropInstance inst = {0};
    inst.generation = FPS_U32_ONE;
    inst.persistent_id = FPS_PERSISTENT_ID_REED_WALL_BASE + room_index;
    inst.room_index = room_index;
    inst.model_kind = FPS_HOSPITAL_PROP_REED_WALL;
    inst.position = position;
    inst.yaw_degrees = yaw_degrees;
    inst.rotation = quat_from_euler(FPS_F32_ZERO, math_deg_to_rad_f32(yaw_degrees), FPS_F32_ZERO);
    inst.scale = vec3_create(FPS_F32_ONE, FPS_F32_ONE, FPS_F32_ONE);
    inst.dimensions = vec3_create(
        FPS_REED_WALL_DEFAULT_DIM_X, FPS_REED_WALL_DEFAULT_DIM_Y, FPS_REED_WALL_DEFAULT_DIM_Z);
    inst.health = FPS_REED_WALL_DEFAULT_HEALTH;
    inst.max_health = FPS_REED_WALL_DEFAULT_HEALTH;
    inst.is_breakable = true;
    *out_instance = inst;
    return ENGINE_RESULT_OK;
}

EngineResult fps_hospital_spawn_default_reed_walls(FpsHospital *hospital)
{
    if (hospital == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t r = FPS_U32_ZERO; r < FPS_HOSPITAL_ROOM_COUNT; r += FPS_U32_ONE) {
        bool exists = false;
        for (uint32_t i = FPS_U32_ZERO; i < hospital->prop_instance_count; i += FPS_U32_ONE) {
            FpsHospitalPropInstance *inst = &hospital->prop_instances[i];
            if (inst->room_index == r && inst->model_kind == FPS_HOSPITAL_PROP_REED_WALL) {
                inst->health = inst->max_health > FPS_U32_ZERO ? inst->max_health : FPS_REED_WALL_DEFAULT_HEALTH;
                inst->max_health = inst->health;
                inst->is_breakable = true;
                inst->is_despawned = false;
                exists = true;
                break;
            }
        }
        if (exists) { continue; }
        if (hospital->prop_instance_count >= FPS_HOSPITAL_PROP_INSTANCE_CAPACITY) {
            return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
        }
        Vec3 pos = vec3_create(
            hospital->rooms[r].center.x + FPS_REED_WALL_OFFSET_X,
            FPS_F32_ZERO,
            hospital->rooms[r].center.z + FPS_REED_WALL_OFFSET_Z);
        EngineResult status = fps_hospital_prop_init_reed_wall(
            &hospital->prop_instances[hospital->prop_instance_count], r, pos, FPS_REED_WALL_YAW_DEG);
        if (status != ENGINE_RESULT_OK) { return status; }
        hospital->prop_instance_count += FPS_U32_ONE;
    }
    hospital->has_props = true;
    return ENGINE_RESULT_OK;
}

EngineResult fps_hospital_damage_prop(
    FpsHospital *hospital, uint32_t prop_index, uint32_t damage, bool *out_broken)
{
    if (out_broken != NULL) { *out_broken = false; }
    if (hospital == NULL || prop_index >= hospital->prop_instance_count || damage == FPS_U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsHospitalPropInstance *inst = &hospital->prop_instances[prop_index];
    if (!inst->is_breakable || inst->is_despawned) {
        return ENGINE_RESULT_OK;
    }
    if (damage >= inst->health) {
        inst->health = FPS_U32_ZERO;
        inst->is_despawned = true;
        inst->generation += FPS_U32_ONE;
        hospital->nav_revision += FPS_U32_ONE;
        if (out_broken != NULL) { *out_broken = true; }
    } else {
        inst->health -= damage;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_hospital_damage_props_in_radius(
    FpsHospital *hospital, Vec3 center, float radius, uint32_t damage, uint32_t *out_broken_count)
{
    if (out_broken_count != NULL) { *out_broken_count = FPS_U32_ZERO; }
    if (hospital == NULL || !isfinite(center.x) || !isfinite(center.y) || !isfinite(center.z) ||
        !isfinite(radius) || radius <= FPS_F32_ZERO || damage == FPS_U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t broken_total = FPS_U32_ZERO;
    for (uint32_t i = FPS_U32_ZERO; i < hospital->prop_instance_count; i += FPS_U32_ONE) {
        const FpsHospitalPropInstance *inst = &hospital->prop_instances[i];
        if (!inst->is_breakable || inst->is_despawned) { continue; }
        float dx = center.x - inst->position.x;
        float dz = center.z - inst->position.z;
        float reach = radius + math_max_f32(inst->dimensions.x, inst->dimensions.z) * FPS_F32_HALF;
        if (dx * dx + dz * dz <= reach * reach) {
            bool broken = false;
            EngineResult status = fps_hospital_damage_prop(hospital, i, damage, &broken);
            if (status != ENGINE_RESULT_OK) { return status; }
            if (broken) { broken_total += FPS_U32_ONE; }
        }
    }
    if (out_broken_count != NULL) { *out_broken_count = broken_total; }
    return ENGINE_RESULT_OK;
}
