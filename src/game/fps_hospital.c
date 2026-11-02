#include "game/fps_hospital.h"
#include <stddef.h>
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_hospital_defs.h"
#include "game/fps_hospital_geometry.h"
#include "math/scalar_ops.h"

EngineResult fps_hospital_init(FpsHospital *hospital)
{
    if (hospital == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    hospital->structure_mesh_path = FPS_PATH_HOSPITAL_STRUCT;
    hospital->has_props = false;
    hospital->active_room_index = FPS_U32_ZERO;

    const char *names[FPS_HOSPITAL_ROOM_COUNT] = {
        FPS_ROOM_NAME_RECEPTION, FPS_ROOM_NAME_TRIAGE, FPS_ROOM_NAME_SURGERY,
        FPS_ROOM_NAME_ICU, FPS_ROOM_NAME_MORGUE, FPS_ROOM_NAME_PHARMACY,
        FPS_ROOM_NAME_SECURITY, FPS_ROOM_NAME_QUARANTINE
    };

    float room_centers_x[FPS_HOSPITAL_ROOM_COUNT] = {
        FPS_ROOM_0_X, FPS_ROOM_1_X, FPS_ROOM_2_X, FPS_ROOM_3_X,
        FPS_ROOM_4_X, FPS_ROOM_5_X, FPS_ROOM_6_X, FPS_ROOM_7_X
    };

    float room_centers_z[FPS_HOSPITAL_ROOM_COUNT] = {
        FPS_ROOM_0_Z, FPS_ROOM_1_Z, FPS_ROOM_2_Z, FPS_ROOM_3_Z,
        FPS_ROOM_4_Z, FPS_ROOM_5_Z, FPS_ROOM_6_Z, FPS_ROOM_7_Z
    };

    uint32_t monster_counts[FPS_HOSPITAL_ROOM_COUNT] = {
        FPS_U32_ZERO, FPS_U32_TWO, FPS_U32_THREE, FPS_U32_THREE,
        FPS_U32_FOUR, FPS_U32_TWO, FPS_U32_THREE, FPS_U32_FIVE
    };

    for (uint32_t i = FPS_U32_ZERO; i < FPS_HOSPITAL_ROOM_COUNT; i += FPS_U32_ONE) {
        FpsHospitalRoom *r = &hospital->rooms[i];
        r->room_name = names[i];
        r->center.x = room_centers_x[i];
        r->center.y = FPS_F32_ZERO;
        r->center.z = room_centers_z[i];
        r->extents.x = FPS_ROOM_EXTENTS_X;
        r->extents.y = FPS_ROOM_EXTENTS_Y;
        r->extents.z = FPS_ROOM_EXTENTS_Z;
        r->monster_spawn_count = monster_counts[i];
        r->is_cleared = (monster_counts[i] == FPS_U32_ZERO);
    }

    const float door_xs[FPS_HOSPITAL_DOOR_COUNT] = {
        FPS_DOOR_0_X, FPS_DOOR_1_X, FPS_DOOR_2_X, FPS_DOOR_3_X,
        FPS_DOOR_4_X, FPS_DOOR_5_X, FPS_DOOR_6_X, FPS_DOOR_7_X
    };

    const float door_zs[FPS_HOSPITAL_DOOR_COUNT] = {
        FPS_DOOR_0_Z, FPS_DOOR_1_Z, FPS_DOOR_2_Z, FPS_DOOR_3_Z,
        FPS_DOOR_4_Z, FPS_DOOR_5_Z, FPS_DOOR_6_Z, FPS_DOOR_7_Z
    };

    for (uint32_t d = FPS_U32_ZERO; d < FPS_HOSPITAL_DOOR_COUNT; d += FPS_U32_ONE) {
        FpsHospitalDoor *door = &hospital->doors[d];
        door->position.x = door_xs[d];
        door->position.y = FPS_F32_ZERO;
        door->position.z = door_zs[d];
        door->is_locked = (d == (FPS_HOSPITAL_DOOR_COUNT - FPS_U32_ONE));
        door->is_open = false;
    }

    return ENGINE_RESULT_OK;
}

static void test_wall_segment(
    Vec3 *pos,
    float r,
    float min_x,
    float max_x,
    float min_z,
    float max_z)
{
    float b_min_x = min_x - r;
    float b_max_x = max_x + r;
    float b_min_z = min_z - r;
    float b_max_z = max_z + r;

    if (pos->x <= b_min_x || pos->x >= b_max_x || pos->z <= b_min_z || pos->z >= b_max_z) {
        return;
    }
    float d_left = pos->x - b_min_x;
    float d_right = b_max_x - pos->x;
    float d_back = pos->z - b_min_z;
    float d_front = b_max_z - pos->z;

    float min_d = d_left;
    if (d_right < min_d) { min_d = d_right; }
    if (d_back < min_d) { min_d = d_back; }
    if (d_front < min_d) { min_d = d_front; }

    if (min_d == d_left) {
        pos->x = b_min_x;
    } else if (min_d == d_right) {
        pos->x = b_max_x;
    } else if (min_d == d_back) {
        pos->z = b_min_z;
    } else {
        pos->z = b_max_z;
    }
}

static EngineResult collide_room_walls(
    const FpsHospital *hospital,
    Vec3 *pos,
    float r,
    uint32_t room_idx)
{
    AABB3 solids[FPS_HOSPITAL_SOLID_CAPACITY] = {0};
    size_t count = FPS_SZ_ZERO;
    EngineResult status = fps_hospital_room_solids(hospital, room_idx, solids, &count);
    if (status != ENGINE_RESULT_OK) { return status; }
    for (size_t solid_index = FPS_HOSPITAL_WALL_START; solid_index < count; solid_index += FPS_SZ_ONE) {
        AABB3 solid = solids[solid_index];
        test_wall_segment(pos, r, solid.min.x, solid.max.x, solid.min.z, solid.max.z);
    }
    return ENGINE_RESULT_OK;
}
EngineResult fps_hospital_get_spawn_position(
    const FpsHospital *hospital,
    Vec3 *out_spawn_position)
{
    if (hospital == NULL || out_spawn_position == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    out_spawn_position->x = hospital->rooms[FPS_U32_ZERO].center.x;
    out_spawn_position->y = FPS_F32_ZERO;
    out_spawn_position->z = hospital->rooms[FPS_U32_ZERO].center.z;
    return ENGINE_RESULT_OK;
}

EngineResult fps_hospital_check_wall_collision(
    const FpsHospital *hospital,
    Vec3 position,
    float radius,
    Vec3 *out_corrected_position)
{
    if (hospital == NULL || out_corrected_position == NULL || !isfinite(radius) || radius < FPS_F32_ZERO ||
        !isfinite(position.x) || !isfinite(position.y) || !isfinite(position.z)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float r = math_max_f32(radius, FPS_F32_HALF);
    float min_x = FPS_HOSPITAL_BOUND_MIN_X + r;
    float max_x = FPS_HOSPITAL_BOUND_MAX_X - r;
    float min_z = FPS_HOSPITAL_BOUND_MIN_Z + r;
    float max_z = FPS_HOSPITAL_BOUND_MAX_Z - r;

    Vec3 pos = position;
    pos.x = math_clamp_f32(pos.x, min_x, max_x);
    pos.z = math_clamp_f32(pos.z, min_z, max_z);

    for (uint32_t i = FPS_U32_ZERO; i < FPS_HOSPITAL_ROOM_COUNT; i += FPS_U32_ONE) {
        EngineResult status = collide_room_walls(hospital, &pos, r, i);
        if (status != ENGINE_RESULT_OK) { return status; }
    }

    *out_corrected_position = pos;
    return ENGINE_RESULT_OK;
}

EngineResult fps_hospital_toggle_door(
    FpsHospital *hospital,
    uint32_t door_index,
    uint32_t *out_audio_event)
{
    if (hospital == NULL || door_index >= FPS_HOSPITAL_DOOR_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsHospitalDoor *door = &hospital->doors[door_index];
    if (door->is_locked) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    door->is_open = !door->is_open;
    if (out_audio_event != NULL) {
        *out_audio_event = FPS_AUDIO_EVENT_EQUIP;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_hospital_get_room_by_position(
    const FpsHospital *hospital,
    Vec3 position,
    uint32_t *out_room_index)
{
    if (hospital == NULL || out_room_index == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t idx = FPS_U32_ZERO; idx < FPS_HOSPITAL_ROOM_COUNT; idx += FPS_U32_ONE) {
        const FpsHospitalRoom *r = &hospital->rooms[idx];
        float dx = math_abs_f32(position.x - r->center.x);
        float dz = math_abs_f32(position.z - r->center.z);
        if (dx <= r->extents.x && dz <= r->extents.z) {
            *out_room_index = idx;
            return ENGINE_RESULT_OK;
        }
    }
    *out_room_index = FPS_U32_ZERO;
    return ENGINE_RESULT_OK;
}
