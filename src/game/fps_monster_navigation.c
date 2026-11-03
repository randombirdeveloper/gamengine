#include "game/fps_monster_navigation.h"
#include <math.h>
#include <stddef.h>
#include "core/core_defs.h"
#include "game/fps_hinged_object.h"
#include "game/fps_hospital_geometry.h"
#include "math/ray3.h"

EngineResult fps_monster_nav_init(FpsMonsterNavPath *nav)
{
    if (nav == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    nav->waypoint_count = U32_ZERO;
    nav->current_waypoint = U32_ZERO;
    nav->last_target = vec3_zero();
    nav->last_nav_revision = U32_ZERO;
    nav->stuck_timer = FPS_F32_ZERO;
    nav->last_position = vec3_zero();
    nav->has_path = false;
    return ENGINE_RESULT_OK;
}

EngineResult fps_monster_nav_invalidate(FpsMonsterNavPath *nav)
{
    if (nav == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    nav->has_path = false;
    nav->waypoint_count = U32_ZERO;
    nav->current_waypoint = U32_ZERO;
    return ENGINE_RESULT_OK;
}

static uint32_t find_closest_passable_door(const FpsHospital *hospital, Vec3 from, Vec3 to)
{
    uint32_t best_door = U32_ZERO;
    float best_cost = FPS_MONSTER_NAV_MAX_COST;
    bool found_passable = false;
    for (uint32_t d = U32_ZERO; d < FPS_HOSPITAL_DOOR_COUNT; d += U32_ONE) {
        const FpsHospitalDoor *door = &hospital->doors[d];
        if (door->is_locked || door->is_despawned) {
            continue;
        }
        bool passable = fps_hinged_object_door_is_passable(door);
        if (found_passable && !passable) {
            continue;
        }
        float d1 = vec3_distance(from, door->position);
        float d2 = vec3_distance(door->position, to);
        float cost = d1 + d2;
        if ((passable && !found_passable) || cost < best_cost) {
            best_cost = cost;
            best_door = d;
            if (passable) {
                found_passable = true;
            }
        }
    }
    return best_door;
}

EngineResult fps_monster_nav_update_path(
    FpsMonsterNavPath *nav,
    const FpsHospital *hospital,
    Vec3 monster_pos,
    Vec3 target_pos,
    uint32_t current_nav_revision)
{
    if (nav == NULL || hospital == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (nav->has_path && nav->last_nav_revision == current_nav_revision) {
        float target_disp = vec3_distance(nav->last_target, target_pos);
        if (target_disp <= FPS_MONSTER_NAV_TARGET_DISP_THRESH) {
            return ENGINE_RESULT_OK;
        }
    }

    Vec3 eye = monster_pos;
    eye.y += FPS_F32_HALF;
    Vec3 aim = target_pos;
    aim.y += FPS_F32_HALF;
    Vec3 diff = vec3_sub(aim, eye);
    float dist = vec3_length(diff);
    float obstruction = dist;
    bool blocked = false;

    if (dist > FPS_F32_ZERO) {
        EngineResult ray_status = fps_hospital_raycast(hospital, ray3_create(eye, diff), dist, &obstruction, &blocked);
        if (ray_status != ENGINE_RESULT_OK) {
            return ray_status;
        }
    }

    nav->waypoint_count = U32_ZERO;
    nav->current_waypoint = U32_ZERO;

    if (!blocked) {
        nav->waypoints[U32_ZERO] = target_pos;
        nav->waypoint_count = U32_ONE;
    } else {
        uint32_t door_idx = find_closest_passable_door(hospital, monster_pos, target_pos);
        Vec3 door_pos = hospital->doors[door_idx].position;
        door_pos.y = monster_pos.y;
        nav->waypoints[U32_ZERO] = door_pos;
        nav->waypoints[U32_ONE] = target_pos;
        nav->waypoint_count = U32_TWO;
    }

    nav->last_target = target_pos;
    nav->last_nav_revision = current_nav_revision;
    nav->has_path = true;
    nav->stuck_timer = FPS_F32_ZERO;
    nav->last_position = monster_pos;
    return ENGINE_RESULT_OK;
}

EngineResult fps_monster_nav_get_direction(
    FpsMonsterNavPath *nav,
    Vec3 current_pos,
    float delta_time,
    Vec3 *out_move_dir,
    bool *out_has_arrived)
{
    if (nav == NULL || out_move_dir == NULL || out_has_arrived == NULL ||
        !isfinite(delta_time) || delta_time < FPS_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!nav->has_path || nav->current_waypoint >= nav->waypoint_count) {
        *out_move_dir = vec3_zero();
        *out_has_arrived = true;
        return ENGINE_RESULT_OK;
    }

    Vec3 target = nav->waypoints[nav->current_waypoint];
    Vec3 delta = vec3_sub(target, current_pos);
    delta.y = FPS_F32_ZERO;
    float dist = vec3_length(delta);

    if (dist <= FPS_MONSTER_NAV_WAYPOINT_REACH_DIST) {
        nav->current_waypoint += U32_ONE;
        if (nav->current_waypoint >= nav->waypoint_count) {
            *out_move_dir = vec3_zero();
            *out_has_arrived = true;
            return ENGINE_RESULT_OK;
        }
        target = nav->waypoints[nav->current_waypoint];
        delta = vec3_sub(target, current_pos);
        delta.y = FPS_F32_ZERO;
        dist = vec3_length(delta);
    }

    if (dist <= FPS_F32_ZERO) {
        *out_move_dir = vec3_zero();
        *out_has_arrived = true;
        return ENGINE_RESULT_OK;
    }

    Vec3 dir = vec3_scale(delta, FPS_F32_ONE / dist);
    float moved = vec3_distance(current_pos, nav->last_position);
    if (moved < (FPS_MONSTER_NAV_STUCK_SPEED_THRESH * delta_time)) {
        nav->stuck_timer += delta_time;
        if (nav->stuck_timer >= FPS_MONSTER_NAV_STUCK_TIMEOUT) {
            Vec3 lateral = vec3_create(-dir.z * FPS_MONSTER_NAV_AVOIDANCE_FORCE, FPS_F32_ZERO, dir.x * FPS_MONSTER_NAV_AVOIDANCE_FORCE);
            dir = vec3_normalize(vec3_add(dir, lateral));
        }
    } else {
        nav->stuck_timer = FPS_F32_ZERO;
    }

    nav->last_position = current_pos;
    *out_move_dir = dir;
    *out_has_arrived = false;
    return ENGINE_RESULT_OK;
}
