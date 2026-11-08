#include "game/fps_hinged_object.h"
#include <float.h>
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_scene_bindings.h"
#include "math/quat.h"
#include "math/ray3.h"
#include "math/scalar_ops.h"

static float extract_xz_scale(Mat4 m)
{
    float sx = sqrtf(m.m[MAT4_IDX_0] * m.m[MAT4_IDX_0] + m.m[MAT4_IDX_2] * m.m[MAT4_IDX_2]);
    return (sx > FPS_HINGE_SCALE_MIN_EPSILON) ? sx : FPS_F32_ONE;
}

EngineResult fps_hinged_object_init_default_door(FpsHingedObjectState *out_state, Vec3 door_position, float parent_yaw_deg, bool is_open)
{
    if (out_state == NULL || !isfinite(door_position.x) || !isfinite(door_position.y) || !isfinite(door_position.z) || !isfinite(parent_yaw_deg)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Vec3 dims = vec3_create(FPS_DOOR_DEFAULT_WIDTH, FPS_ROOM_EXTENTS_Y, FPS_HOSPITAL_WALL_THICK);
    float ang = is_open ? FPS_HINGE_DEFAULT_OPEN_DEG : FPS_F32_ZERO;
    *out_state = (FpsHingedObjectState){
        .parent_position = vec3_create(door_position.x, door_position.y + dims.y * FPS_F32_HALF, door_position.z),
        .parent_yaw_deg = parent_yaw_deg,
        .hinge_offset = vec3_create(-dims.x * FPS_F32_HALF + dims.z * FPS_F32_HALF, FPS_F32_ZERO, FPS_F32_ZERO),
        .handle_offset = vec3_create(FPS_HINGE_HANDLE_OFFSET_X, FPS_F32_ZERO, FPS_F32_ZERO),
        .leaf_dimensions = dims, .open_angle_deg = FPS_HINGE_DEFAULT_OPEN_DEG, .current_angle_deg = ang, .target_angle_deg = ang,
        .angular_speed_deg_per_sec = FPS_HINGE_DEFAULT_SPEED_DEG, .max_substep_deg = FPS_HINGE_DEFAULT_MAX_SUBSTEP_DEG,
        .passable_angle_deg = FPS_HINGE_DEFAULT_PASSABLE_DEG, .open_direction = FPS_HINGE_DIR_POSITIVE,
        .obstruction_policy = FPS_HINGE_OBSTRUCT_STOP, .is_open = is_open
    };
    return ENGINE_RESULT_OK;
}

EngineResult fps_hinged_object_from_door(const FpsHospitalDoor *door, bool along_x, float room_height, FpsHingedObjectState *out_state)
{
    if (door == NULL || out_state == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    float yaw = (fabsf(door->yaw_degrees) > MATH_EPSILON_F32) ? door->yaw_degrees : (along_x ? FPS_F32_ZERO : FPS_HINGE_DEFAULT_OPEN_DEG);
    EngineResult res = fps_hinged_object_init_default_door(out_state, door->position, yaw, door->is_open);
    if (res != ENGINE_RESULT_OK) { return res; }
    float h = (door->has_hinge_state && door->leaf_dimensions.y > FPS_F32_ZERO) ? door->leaf_dimensions.y :
        (room_height > FPS_F32_ZERO ? room_height : FPS_ROOM_EXTENTS_Y);
    float w = (door->has_hinge_state && door->leaf_dimensions.x > FPS_F32_ZERO) ? door->leaf_dimensions.x : FPS_DOOR_DEFAULT_WIDTH;
    float t = (door->has_hinge_state && door->leaf_dimensions.z > FPS_F32_ZERO) ? door->leaf_dimensions.z : FPS_HOSPITAL_WALL_THICK;
    out_state->leaf_dimensions = vec3_create(w, h, t);
    out_state->parent_position = vec3_create(door->position.x, door->position.y + h * FPS_F32_HALF, door->position.z);
    out_state->hinge_offset = (door->has_hinge_state && vec3_length_sq(door->hinge_offset) > MATH_EPSILON_F32) ?
        door->hinge_offset : vec3_create(-w * FPS_F32_HALF + t * FPS_F32_HALF, FPS_F32_ZERO, FPS_F32_ZERO);
    if (door->has_hinge_state && vec3_length_sq(door->handle_offset) > MATH_EPSILON_F32) { out_state->handle_offset = door->handle_offset; }
    out_state->closed_angle_deg = door->has_hinge_state ? door->closed_angle_deg : FPS_F32_ZERO;
    out_state->open_angle_deg = (door->has_hinge_state && door->open_angle_deg > FPS_F32_ZERO) ? door->open_angle_deg : FPS_HINGE_DEFAULT_OPEN_DEG;
    out_state->open_direction = (door->open_direction != I32_ZERO) ? door->open_direction : FPS_HINGE_DIR_POSITIVE;
    out_state->obstruction_policy = (door->obstruction_policy == (uint32_t)FPS_HINGE_OBSTRUCT_REOPEN) ? FPS_HINGE_OBSTRUCT_REOPEN : FPS_HINGE_OBSTRUCT_STOP;
    out_state->current_angle_deg = (door->is_moving || door->has_explicit_angle) ? door->current_angle_deg :
        (door->is_open ? ((float)out_state->open_direction * out_state->open_angle_deg) : out_state->closed_angle_deg);
    out_state->target_angle_deg = (door->is_moving || door->has_explicit_angle) ? door->target_angle_deg : out_state->current_angle_deg;
    out_state->is_moving = door->is_moving;
    out_state->obstructed = door->obstructed;
    return ENGINE_RESULT_OK;
}

EngineResult fps_hinged_object_apply_to_door(const FpsHingedObjectState *state, FpsHospitalDoor *door)
{
    if (state == NULL || door == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    door->hinge_offset = state->hinge_offset;
    door->handle_offset = state->handle_offset;
    door->leaf_dimensions = state->leaf_dimensions;
    door->closed_angle_deg = state->closed_angle_deg;
    door->open_angle_deg = state->open_angle_deg;
    door->current_angle_deg = state->current_angle_deg;
    door->target_angle_deg = state->target_angle_deg;
    door->open_direction = state->open_direction;
    door->obstruction_policy = (uint32_t)state->obstruction_policy;
    door->is_open = state->is_open;
    door->is_moving = state->is_moving;
    door->obstructed = state->obstructed;
    door->has_hinge_state = true;
    door->has_explicit_angle = true;
    return ENGINE_RESULT_OK;
}

EngineResult fps_hinged_object_from_prop(const FpsHospitalPropInstance *prop, FpsHingedObjectState *out_state)
{
    if (prop == NULL || out_state == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    bool is_f = (prop->model_kind == FPS_HOSPITAL_PROP_FRIDGE || prop->role_id == FPS_INTERACTABLE_ROLE_FRIDGE);
    Vec3 dims = (prop->has_hinge_state && prop->leaf_dimensions.x > FPS_F32_ZERO) ? prop->leaf_dimensions :
        (is_f ? vec3_create(FPS_FRIDGE_LEAF_DIM_X, FPS_FRIDGE_LEAF_DIM_Y, FPS_FRIDGE_LEAF_DIM_Z) : prop->dimensions);
    if (dims.x <= FPS_F32_ZERO || dims.y <= FPS_F32_ZERO || dims.z <= FPS_F32_ZERO) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    EngineResult res = fps_hinged_object_init_default_door(out_state, prop->position, prop->yaw_degrees, prop->is_open);
    if (res != ENGINE_RESULT_OK) { return res; }
    out_state->leaf_dimensions = dims;
    float fz = is_f ? ((prop->dimensions.z - dims.z) * FPS_F32_HALF) : FPS_F32_ZERO, yr = math_deg_to_rad_f32(prop->yaw_degrees);
    out_state->parent_position = vec3_create(prop->position.x + sinf(yr) * fz, prop->position.y + dims.y * FPS_F32_HALF, prop->position.z + cosf(yr) * fz);
    out_state->hinge_offset = (prop->has_hinge_state && vec3_length_sq(prop->hinge_offset) > MATH_EPSILON_F32) ?
        prop->hinge_offset : vec3_create(is_f ? FPS_FRIDGE_HINGE_OFFSET_X : (-dims.x * FPS_F32_HALF + dims.z * FPS_F32_HALF), FPS_F32_ZERO, FPS_F32_ZERO);
    out_state->handle_offset = (vec3_length_sq(prop->handle_offset) > MATH_EPSILON_F32) ? prop->handle_offset :
        (is_f ? vec3_create(FPS_FRIDGE_HANDLE_OFFSET_X, FPS_F32_ZERO, FPS_FRIDGE_HANDLE_OFFSET_Z) : prop->handle_offset);
    out_state->closed_angle_deg = prop->closed_angle_deg;
    out_state->open_angle_deg = (prop->open_angle_deg > FPS_F32_ZERO) ? prop->open_angle_deg : (is_f ? FPS_FRIDGE_OPEN_ANGLE_DEG : FPS_HINGE_DEFAULT_OPEN_DEG);
    out_state->open_direction = (prop->open_direction != I32_ZERO) ? prop->open_direction : (is_f ? FPS_HINGE_DIR_NEGATIVE : FPS_HINGE_DIR_POSITIVE);
    out_state->obstruction_policy = (prop->obstruction_policy == (uint32_t)FPS_HINGE_OBSTRUCT_REOPEN) ? FPS_HINGE_OBSTRUCT_REOPEN : FPS_HINGE_OBSTRUCT_STOP;
    out_state->current_angle_deg = (prop->is_moving || prop->has_explicit_angle) ? prop->current_angle_deg :
        (prop->is_open ? ((float)out_state->open_direction * out_state->open_angle_deg) : out_state->closed_angle_deg);
    out_state->target_angle_deg = (prop->is_moving || prop->has_explicit_angle) ? prop->target_angle_deg : out_state->current_angle_deg;
    out_state->is_moving = prop->is_moving;
    out_state->obstructed = prop->obstructed;
    return ENGINE_RESULT_OK;
}

EngineResult fps_hinged_object_apply_to_prop(const FpsHingedObjectState *state, FpsHospitalPropInstance *prop)
{
    if (state == NULL || prop == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    prop->hinge_offset = state->hinge_offset;
    prop->handle_offset = state->handle_offset;
    prop->leaf_dimensions = state->leaf_dimensions;
    prop->closed_angle_deg = state->closed_angle_deg;
    prop->open_angle_deg = state->open_angle_deg;
    prop->current_angle_deg = state->current_angle_deg;
    prop->target_angle_deg = state->target_angle_deg;
    prop->open_direction = state->open_direction;
    prop->obstruction_policy = (uint32_t)state->obstruction_policy;
    prop->is_open = state->is_open;
    prop->is_moving = state->is_moving;
    prop->obstructed = state->obstructed;
    prop->has_hinge_state = true;
    prop->has_explicit_angle = true;
    return ENGINE_RESULT_OK;
}

EngineResult fps_hinged_object_compute_pose(const FpsHingedObjectState *state, FpsHingedPose *out_pose)
{
    if (state == NULL || out_pose == NULL || !isfinite(state->parent_position.x) || !isfinite(state->parent_position.y) ||
        !isfinite(state->parent_position.z) || !isfinite(state->parent_yaw_deg) || !isfinite(state->current_angle_deg) ||
        !isfinite(state->leaf_dimensions.x) || !isfinite(state->leaf_dimensions.y) || !isfinite(state->leaf_dimensions.z) ||
        state->leaf_dimensions.x <= FPS_F32_ZERO || state->leaf_dimensions.y <= FPS_F32_ZERO || state->leaf_dimensions.z <= FPS_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsHingedPose p = {0};
    p.parent_transform = mat4_from_trs(state->parent_position, quat_from_euler(FPS_F32_ZERO, math_deg_to_rad_f32(state->parent_yaw_deg), FPS_F32_ZERO), vec3_create(FPS_F32_ONE, FPS_F32_ONE, FPS_F32_ONE));
    p.hinge_transform = mat4_from_translation(state->hinge_offset);
    p.angle_transform = mat4_from_quat(quat_from_euler(FPS_F32_ZERO, math_deg_to_rad_f32(state->current_angle_deg), FPS_F32_ZERO));
    p.inverse_hinge_transform = mat4_from_translation(vec3_scale(state->hinge_offset, -FPS_F32_ONE));
    p.leaf_transform = mat4_from_translation(state->leaf_offset);
    p.world_transform = mat4_mul(p.parent_transform, mat4_mul(p.hinge_transform, mat4_mul(p.angle_transform, mat4_mul(p.inverse_hinge_transform, p.leaf_transform))));
    Vec3 half_ext = vec3_scale(state->leaf_dimensions, FPS_F32_HALF);
    p.model_matrix = mat4_mul(p.world_transform, mat4_from_scale(half_ext));
    p.local_bounds = aabb3_create(vec3_scale(half_ext, -FPS_F32_ONE), half_ext);
    p.world_bounds = aabb3_transform(p.local_bounds, p.world_transform);
    p.handle_world_position = mat4_transform_vec3(p.world_transform, state->handle_offset);
    *out_pose = p;
    return ENGINE_RESULT_OK;
}

bool fps_hinged_object_is_passable(const FpsHingedObjectState *state)
{
    if (state == NULL) { return false; }
    float thresh = (state->passable_angle_deg > FPS_F32_ZERO) ? state->passable_angle_deg : FPS_HINGE_DEFAULT_PASSABLE_DEG;
    return fabsf(state->current_angle_deg - state->closed_angle_deg) >= thresh;
}

bool fps_hinged_object_door_is_passable(const FpsHospitalDoor *door)
{
    if (door == NULL || door->is_locked || door->is_despawned) { return false; }
    if (door->is_moving || door->has_explicit_angle) {
        return fabsf(door->current_angle_deg - door->closed_angle_deg) >= FPS_HINGE_DEFAULT_PASSABLE_DEG;
    }
    return door->is_open;
}

bool fps_hinged_object_circle_overlaps_obb(Vec3 center, float radius, Mat4 world_transform, AABB3 local_bounds)
{
    Mat4 inv = {0};
    if (!mat4_inverse(world_transform, &inv)) { return false; }
    float r = radius / extract_xz_scale(world_transform);
    Vec3 lp = mat4_transform_vec3(inv, center);
    return (lp.x > local_bounds.min.x - r && lp.x < local_bounds.max.x + r && lp.z > local_bounds.min.z - r && lp.z < local_bounds.max.z + r);
}

void fps_hinged_object_resolve_circle_obb(Vec3 *in_out_pos, float radius, Mat4 world_transform, AABB3 local_bounds)
{
    if (in_out_pos == NULL) { return; }
    Mat4 inv = {0};
    if (!mat4_inverse(world_transform, &inv)) { return; }
    float r = radius / extract_xz_scale(world_transform);
    Vec3 lp = mat4_transform_vec3(inv, *in_out_pos);
    float b_min_x = local_bounds.min.x - r, b_max_x = local_bounds.max.x + r;
    float b_min_z = local_bounds.min.z - r, b_max_z = local_bounds.max.z + r;
    if (lp.x <= b_min_x || lp.x >= b_max_x || lp.z <= b_min_z || lp.z >= b_max_z) { return; }
    float dl = lp.x - b_min_x, dr = b_max_x - lp.x, db = lp.z - b_min_z, df = b_max_z - lp.z;
    float min_d = math_min_f32(math_min_f32(dl, dr), math_min_f32(db, df));
    if (min_d == dl) { lp.x = b_min_x; } else if (min_d == dr) { lp.x = b_max_x; } else if (min_d == db) { lp.z = b_min_z; } else { lp.z = b_max_z; }
    Vec3 wp = mat4_transform_vec3(world_transform, lp);
    in_out_pos->x = wp.x;
    in_out_pos->z = wp.z;
}

bool fps_hinged_object_sweep_obb(
    Vec3 start, Vec3 delta, float radius, Mat4 world_transform, AABB3 local_bounds, double *in_out_fraction, Vec3 *out_normal)
{
    if (in_out_fraction == NULL || out_normal == NULL) { return false; }
    Mat4 inv = {0};
    if (!mat4_inverse(world_transform, &inv)) { return false; }
    float r = radius / extract_xz_scale(world_transform);
    AABB3 box = aabb3_create(vec3_create(local_bounds.min.x - r, -FLT_MAX, local_bounds.min.z - r),
        vec3_create(local_bounds.max.x + r, FLT_MAX, local_bounds.max.z + r));
    Ray3 ray = {mat4_transform_vec3(inv, start), mat4_transform_vec3_dir(inv, delta)};
    Ray3AabbContact hit = {0};
    if (!ray3_intersect_aabb_contact(ray, box, false, &hit) || hit.entry < DOUBLE_ZERO || hit.exit <= DOUBLE_ZERO || hit.entry > *in_out_fraction) { return false; }
    *in_out_fraction = hit.entry;
    Vec3 wn = mat4_transform_vec3_dir(world_transform, hit.normal);
    wn.y = FPS_F32_ZERO;
    *out_normal = vec3_normalize(wn);
    return true;
}

EngineResult fps_hinged_object_step(
    FpsHingedObjectState *state, float delta_time, const FpsHingeObstacle *obstacles, size_t obstacle_count, uint32_t *in_out_nav_revision)
{
    if (state == NULL || !isfinite(delta_time) || delta_time < FPS_F32_ZERO || (obstacle_count > SIZE_ZERO && obstacles == NULL)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    bool was_passable = fps_hinged_object_is_passable(state);
    float diff = state->target_angle_deg - state->current_angle_deg;
    if (fabsf(diff) <= MATH_EPSILON_F32 || delta_time == FPS_F32_ZERO) {
        if (fabsf(diff) <= MATH_EPSILON_F32) { state->current_angle_deg = state->target_angle_deg; state->is_moving = false; }
        return ENGINE_RESULT_OK;
    }
    state->is_moving = true;
    state->obstructed = false;
    float speed = (state->angular_speed_deg_per_sec > FPS_F32_ZERO) ? state->angular_speed_deg_per_sec : FPS_HINGE_DEFAULT_SPEED_DEG;
    float total_delta = math_clamp_f32(diff, -speed * delta_time, speed * delta_time);
    float sub_max = (state->max_substep_deg > FPS_F32_ZERO) ? state->max_substep_deg : FPS_HINGE_DEFAULT_MAX_SUBSTEP_DEG;
    uint32_t steps = (uint32_t)math_clamp_f32(ceilf(fabsf(total_delta) / sub_max), (float)FPS_U32_ONE, (float)FPS_HINGE_MAX_SUBSTEPS);
    float step_deg = total_delta / (float)steps;
    FpsHingedPose cur_pose = {0};
    if (fps_hinged_object_compute_pose(state, &cur_pose) != ENGINE_RESULT_OK) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    bool closing = fabsf(state->target_angle_deg - state->closed_angle_deg) < fabsf(state->current_angle_deg - state->closed_angle_deg);
    for (uint32_t s = FPS_U32_ZERO; s < steps; s += FPS_U32_ONE) {
        FpsHingedObjectState cand = *state;
        cand.current_angle_deg = state->current_angle_deg + step_deg;
        FpsHingedPose pose = {0};
        if (fps_hinged_object_compute_pose(&cand, &pose) != ENGINE_RESULT_OK) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
        bool blocked = false;
        for (size_t i = SIZE_ZERO; i < obstacle_count; i += SIZE_ONE) {
            if (fps_hinged_object_circle_overlaps_obb(obstacles[i].position, obstacles[i].radius, pose.world_transform, pose.local_bounds) &&
                (closing || !fps_hinged_object_circle_overlaps_obb(obstacles[i].position, obstacles[i].radius, cur_pose.world_transform, cur_pose.local_bounds))) {
                blocked = true; break;
            }
        }
        if (blocked) {
            state->obstructed = true;
            if (state->obstruction_policy == FPS_HINGE_OBSTRUCT_REOPEN && closing) {
                int32_t dir = (state->open_direction != I32_ZERO) ? state->open_direction : FPS_HINGE_DIR_POSITIVE;
                state->target_angle_deg = (float)dir * state->open_angle_deg;
                state->is_open = true; state->is_moving = true;
            } else {
                state->target_angle_deg = state->current_angle_deg; state->is_moving = false;
            }
            break;
        }
        state->current_angle_deg = cand.current_angle_deg;
        cur_pose = pose;
    }
    if (!state->obstructed && fabsf(state->target_angle_deg - state->current_angle_deg) <= MATH_EPSILON_F32) {
        state->current_angle_deg = state->target_angle_deg;
        state->is_moving = false;
    }
    if (was_passable != fps_hinged_object_is_passable(state) && in_out_nav_revision != NULL) { *in_out_nav_revision += FPS_U32_ONE; }
    return ENGINE_RESULT_OK;
}

EngineResult fps_hinged_object_step_hospital(
    FpsHospital *hospital, float delta_time, const FpsHingeObstacle *obstacles, size_t obstacle_count)
{
    if (hospital == NULL || !isfinite(delta_time) || delta_time < FPS_F32_ZERO || (obstacle_count > SIZE_ZERO && obstacles == NULL)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t d = FPS_U32_ZERO; d < FPS_HOSPITAL_DOOR_COUNT; d += FPS_U32_ONE) {
        FpsHospitalDoor *door = &hospital->doors[d];
        if (door->is_despawned || !door->is_moving) { continue; }
        bool along_x = fabsf(fmodf(fabsf(door->yaw_degrees), FPS_HINGE_AXIS_HALF_TURN_DEG) - FPS_HINGE_AXIS_RIGHT_ANGLE_DEG) > FPS_HINGE_AXIS_THRESHOLD_DEG;
        FpsHingedObjectState st = {0};
        EngineResult res = fps_hinged_object_from_door(door, along_x, hospital->rooms[FPS_U32_ZERO].extents.y > FPS_F32_ZERO ? hospital->rooms[FPS_U32_ZERO].extents.y : FPS_ROOM_EXTENTS_Y, &st);
        if (res == ENGINE_RESULT_OK) { res = fps_hinged_object_step(&st, delta_time, obstacles, obstacle_count, &hospital->nav_revision); }
        if (res == ENGINE_RESULT_OK) { res = fps_hinged_object_apply_to_door(&st, door); }
        if (res != ENGINE_RESULT_OK) { return res; }
    }
    for (uint32_t p = FPS_U32_ZERO; p < hospital->prop_instance_count; p += FPS_U32_ONE) {
        FpsHospitalPropInstance *prop = &hospital->prop_instances[p];
        if (prop->is_despawned || !prop->has_hinge_state || !prop->is_moving) { continue; }
        FpsHingedObjectState st = {0};
        EngineResult res = fps_hinged_object_from_prop(prop, &st);
        if (res == ENGINE_RESULT_OK) { res = fps_hinged_object_step(&st, delta_time, obstacles, obstacle_count, NULL); }
        if (res == ENGINE_RESULT_OK) { res = fps_hinged_object_apply_to_prop(&st, prop); }
        if (res != ENGINE_RESULT_OK) { return res; }
    }
    return ENGINE_RESULT_OK;
}
