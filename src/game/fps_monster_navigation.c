#include "game/fps_monster_navigation.h"
#include <math.h>
#include <stddef.h>
#include "core/core_defs.h"
#include "game/fps_hinged_object.h"
#include "game/fps_hospital_geometry.h"
#include "game/fps_navigation_graph.h"

EngineResult fps_monster_nav_init(FpsMonsterNavPath *nav)
{
    if (nav == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    nav->settings = (FpsNavigationSettings)FPS_MONSTER_NAV_FIXTURE_SETTINGS;
    nav->agent_radius = FPS_F32_HALF;
    nav->query_permitted = true;
    nav->query_used = false;
    nav->waypoint_count = U32_ZERO;
    nav->current_waypoint = U32_ZERO;
    nav->last_target = vec3_zero();
    nav->last_nav_revision = U32_ZERO;
    nav->stuck_timer = FPS_F32_ZERO;
    nav->last_position = vec3_zero();
    nav->has_path = false;
    nav->has_query = false;
    return ENGINE_RESULT_OK;
}

EngineResult fps_monster_nav_invalidate(FpsMonsterNavPath *nav)
{
    if (nav == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    nav->has_path = false;
    nav->has_query = false;
    nav->waypoint_count = U32_ZERO;
    nav->current_waypoint = U32_ZERO;
    return ENGINE_RESULT_OK;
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
    if (!isfinite(monster_pos.x) || !isfinite(monster_pos.y) || !isfinite(monster_pos.z) ||
        !isfinite(target_pos.x) || !isfinite(target_pos.y) || !isfinite(target_pos.z)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    nav->query_used = false;
    if (nav->has_query && nav->last_nav_revision == current_nav_revision &&
        vec3_distance(nav->last_target, target_pos) <= hospital->navigation.target_displacement &&
        nav->stuck_timer < hospital->navigation.stuck_timeout) { return ENGINE_RESULT_OK; }
    nav->has_query = false;
    nav->settings = hospital->navigation;
    if (!nav->query_permitted) { return fps_monster_nav_invalidate(nav); }
    nav->query_used = true;
    FpsNavigationRequest request = {hospital, monster_pos, target_pos, nav->agent_radius};
    EngineResult status = fps_navigation_graph_search(&request, nav);
    if (status != ENGINE_RESULT_OK) { return status; }

    nav->last_target = target_pos;
    nav->last_nav_revision = current_nav_revision;
    nav->has_query = true;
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

    if (dist <= nav->settings.waypoint_reach) {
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
    if (moved < (nav->settings.stuck_speed * delta_time)) {
        nav->stuck_timer += delta_time;
        if (nav->stuck_timer >= nav->settings.stuck_timeout) {
            Vec3 lateral = vec3_create(-dir.z * nav->settings.avoidance_force, FPS_F32_ZERO, dir.x * nav->settings.avoidance_force);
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
