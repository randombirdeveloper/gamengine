#include "game/fps_hospital_geometry.h"
#include <math.h>
#include "game/fps_hospital_defs.h"
#include "game/fps_hospital_props.h"
#include "math/scalar_ops.h"

static AABB3 make_solid(float minimum_x, float maximum_x, float minimum_z, float maximum_z, float height)
{
    return aabb3_create(vec3_create(minimum_x, FPS_F32_ZERO, minimum_z),
        vec3_create(maximum_x, height, maximum_z));
}

uint32_t fps_hospital_solid_door_index(const FpsHospital *hospital, AABB3 solid)
{
    if (hospital == NULL || fabsf(solid.min.y) > MATH_EPSILON_F32) { return FPS_HOSPITAL_DOOR_COUNT; }
    Vec3 size = aabb3_extents(solid);
    if (fabsf(size.x - FPS_DOORWAY_HALF_WIDTH * FPS_F32_TWO) > MATH_EPSILON_F32 &&
        fabsf(size.z - FPS_DOORWAY_HALF_WIDTH * FPS_F32_TWO) > MATH_EPSILON_F32) { return FPS_HOSPITAL_DOOR_COUNT; }
    Vec3 center = aabb3_center(solid);
    for (uint32_t index = FPS_U32_ZERO; index < FPS_HOSPITAL_DOOR_COUNT; index += FPS_U32_ONE) {
        const FpsHospitalDoor *door = &hospital->doors[index];
        if (!door->is_open && fabsf(center.x - door->position.x) <= MATH_EPSILON_F32 &&
            fabsf(center.z - door->position.z) <= MATH_EPSILON_F32) { return index; }
    }
    return FPS_HOSPITAL_DOOR_COUNT;
}

static void add_wall(
    AABB3 *solids, size_t *count, bool along_x, float plane,
    float minimum, float maximum, float height)
{
    if (maximum <= minimum) {
        return;
    }
    float near_plane = plane - FPS_HOSPITAL_WALL_HALF_THICK;
    float far_plane = plane + FPS_HOSPITAL_WALL_HALF_THICK;
    solids[*count] = along_x ? make_solid(minimum, maximum, near_plane, far_plane, height) :
        make_solid(near_plane, far_plane, minimum, maximum, height);
    *count += FPS_SZ_ONE;
}

static void add_room_wall(
    const FpsHospital *hospital, const FpsHospitalRoom *room, uint32_t side,
    AABB3 *solids, size_t *count)
{
    bool along_x = side < FPS_U32_TWO;
    bool positive = side % FPS_U32_TWO == FPS_U32_ZERO;
    float plane = (along_x ? room->center.z : room->center.x) +
        (positive ? FPS_F32_ONE : -FPS_F32_ONE) * (along_x ? room->extents.z : room->extents.x);
    float center = along_x ? room->center.x : room->center.z;
    float extent = along_x ? room->extents.x : room->extents.z;
    float cursor = center - extent;
    float end = center + extent;
    for (uint32_t step = FPS_U32_ZERO; step < FPS_HOSPITAL_DOOR_COUNT; step += FPS_U32_ONE) {
        const FpsHospitalDoor *next = NULL;
        float next_center = end;
        for (uint32_t index = FPS_U32_ZERO; index < FPS_HOSPITAL_DOOR_COUNT; index += FPS_U32_ONE) {
            const FpsHospitalDoor *door = &hospital->doors[index];
            float door_plane = along_x ? door->position.z : door->position.x;
            float door_center = along_x ? door->position.x : door->position.z;
            if (fabsf(door_plane - plane) <= MATH_EPSILON_F32 &&
                door_center - FPS_DOORWAY_HALF_WIDTH >= cursor &&
                door_center + FPS_DOORWAY_HALF_WIDTH <= end && door_center < next_center) {
                next = door;
                next_center = door_center;
            }
        }
        if (next == NULL) { break; }
        add_wall(solids, count, along_x, plane, cursor, next_center - FPS_DOORWAY_HALF_WIDTH, room->extents.y);
        if (!next->is_open) {
            add_wall(solids, count, along_x, plane, next_center - FPS_DOORWAY_HALF_WIDTH,
                next_center + FPS_DOORWAY_HALF_WIDTH, room->extents.y);
        }
        cursor = next_center + FPS_DOORWAY_HALF_WIDTH;
    }
    add_wall(solids, count, along_x, plane, cursor, end, room->extents.y);
}
EngineResult fps_hospital_room_solids(
    const FpsHospital *hospital, uint32_t room_index,
    AABB3 solids[FPS_HOSPITAL_SOLID_CAPACITY], size_t *out_count)
{
    if (hospital == NULL || solids == NULL || out_count == NULL || room_index >= FPS_HOSPITAL_ROOM_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_count = FPS_SZ_ZERO;
    const FpsHospitalRoom *room = &hospital->rooms[room_index];
    if (!isfinite(room->center.x) || !isfinite(room->center.z) ||
        !isfinite(room->extents.x) || !isfinite(room->extents.y) || !isfinite(room->extents.z) ||
        room->extents.x <= FPS_F32_ZERO || room->extents.y <= FPS_F32_ZERO || room->extents.z <= FPS_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    solids[FPS_HOSPITAL_FLOOR_SOLID] = aabb3_create(
        vec3_create(room->center.x - room->extents.x, -FPS_HOSPITAL_WALL_THICK, room->center.z - room->extents.z),
        vec3_create(room->center.x + room->extents.x, FPS_F32_ZERO, room->center.z + room->extents.z));
    solids[FPS_HOSPITAL_CEILING_SOLID] = aabb3_create(
        vec3_create(room->center.x - room->extents.x, room->extents.y, room->center.z - room->extents.z),
        vec3_create(room->center.x + room->extents.x, room->extents.y + FPS_HOSPITAL_WALL_THICK, room->center.z + room->extents.z));
    *out_count = FPS_HOSPITAL_WALL_START;
    for (uint32_t side = FPS_U32_ZERO; side < FPS_HOSPITAL_SIDE_COUNT; side += FPS_U32_ONE) {
        add_room_wall(hospital, room, side, solids, out_count);
    }
    if (hospital->has_props) {
        for (uint32_t kind = FPS_U32_ZERO; kind < FPS_HOSPITAL_PROP_KIND_COUNT; kind += FPS_U32_ONE) {
            Mat4 model = {0};
            EngineResult status = fps_hospital_prop_geometry(hospital, room_index, kind, &model, &solids[*out_count]);
            if (status != ENGINE_RESULT_OK) { return status; }
            *out_count += FPS_SZ_ONE;
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_hospital_raycast(
    const FpsHospital *hospital, Ray3 ray, float maximum_distance, float *out_distance, bool *out_hit)
{
    if (hospital == NULL || out_distance == NULL || out_hit == NULL ||
        !isfinite(maximum_distance) || maximum_distance <= FPS_F32_ZERO ||
        !isfinite(ray.origin.x) || !isfinite(ray.origin.y) || !isfinite(ray.origin.z) ||
        !isfinite(ray.direction.x) || !isfinite(ray.direction.y) || !isfinite(ray.direction.z) ||
        vec3_length_sq(ray.direction) <= MATH_EPSILON_F32) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_distance = maximum_distance;
    *out_hit = false;
    ray = ray3_create(ray.origin, ray.direction);
    for (uint32_t room_index = FPS_U32_ZERO; room_index < FPS_HOSPITAL_ROOM_COUNT; room_index += FPS_U32_ONE) {
        AABB3 solids[FPS_HOSPITAL_SOLID_CAPACITY] = {0};
        size_t count = FPS_SZ_ZERO;
        EngineResult status = fps_hospital_room_solids(hospital, room_index, solids, &count);
        if (status != ENGINE_RESULT_OK) {
            return status;
        }
        for (size_t solid_index = FPS_SZ_ZERO; solid_index < count; solid_index += FPS_SZ_ONE) {
            float distance = FPS_F32_ZERO;
            if (ray3_intersect_aabb(ray, solids[solid_index], &distance, NULL) && distance <= *out_distance) {
                *out_distance = distance;
                *out_hit = true;
            }
        }
    }
    return ENGINE_RESULT_OK;
}
