#include "game/fps_room_light.h"
#include <string.h>
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_interaction_focus.h"
#include "game/fps_interaction_focus_defs.h"
#include "game/fps_player.h"
#include "game/fps_scene_bindings_defs.h"
#include "game/fps_surface_query.h"
#include "math/scalar_ops.h"

static EngineResult mount_switch(FpsRoomLightManager *manager, const FpsHospital *hospital, uint32_t room_index)
{
    FpsSurfaceList surfaces = {0};
    EngineResult status = fps_surface_query_room(hospital, room_index, &surfaces);
    if (status != ENGINE_RESULT_OK) { return status; }
    Vec3 anchor = hospital->doors[room_index].position;
    Vec3 room_center = hospital->rooms[room_index].center;
    float nearest_distance = INFINITY;
    for (size_t surface_index = INDEX_FIRST; surface_index < surfaces.count; surface_index += INDEX_STEP) {
        const FpsWorldSurface *surface = &surfaces.entries[surface_index];
        if (surface->kind != FPS_SURFACE_WALL) { continue; }
        AABB3 wall = surface->bounds;
        Vec3 wall_extents = aabb3_half_extents(wall);
        bool along_x = wall_extents.x > wall_extents.z;
        Vec3 extents = vec3_create(along_x ? FPS_ROOM_LIGHT_SWITCH_HALF_WIDTH : FPS_ROOM_LIGHT_SWITCH_HALF_DEPTH,
            FPS_ROOM_LIGHT_SWITCH_HALF_HEIGHT, along_x ? FPS_ROOM_LIGHT_SWITCH_HALF_DEPTH : FPS_ROOM_LIGHT_SWITCH_HALF_WIDTH);
        if ((along_x ? wall_extents.x : wall_extents.z) < FPS_ROOM_LIGHT_SWITCH_HALF_WIDTH) { continue; }
        if (FPS_ROOM_LIGHT_SWITCH_HEIGHT - extents.y < wall.min.y ||
            FPS_ROOM_LIGHT_SWITCH_HEIGHT + extents.y > wall.max.y) { continue; }
        Vec3 position = vec3_create(
            math_clamp_f32(anchor.x, wall.min.x + extents.x, wall.max.x - extents.x),
            FPS_ROOM_LIGHT_SWITCH_HEIGHT,
            math_clamp_f32(anchor.z, wall.min.z + extents.z, wall.max.z - extents.z));
        if (along_x) {
            position.z = room_center.z < wall.min.z ? wall.min.z - extents.z : wall.max.z + extents.z;
        } else {
            position.x = room_center.x < wall.min.x ? wall.min.x - extents.x : wall.max.x + extents.x;
        }
        float distance = vec3_distance_sq(anchor, position);
        if (distance >= nearest_distance) { continue; }
        nearest_distance = distance;
        manager->switch_positions[room_index] = position;
        manager->switch_half_extents[room_index] = extents;
    }
    return isfinite(nearest_distance) ? ENGINE_RESULT_OK : ENGINE_RESULT_ERR_NOT_FOUND;
}

EngineResult fps_room_light_init(
    FpsRoomLightManager *mgr,
    const FpsHospital *hospital)
{
    if (mgr == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(mgr, (int)INDEX_FIRST, sizeof(FpsRoomLightManager));
    mgr->room_count = FPS_ROOM_LIGHT_COUNT;

    for (uint32_t i = INDEX_FIRST; i < FPS_ROOM_LIGHT_COUNT; ++i) {
        mgr->is_lit[i] = FPS_ROOM_LIGHT_DEFAULT_LIT;
        mgr->ambient[i] = FPS_ROOM_LIGHT_DEFAULT_AMBIENT;
        if (hospital != NULL) {
            EngineResult status = mount_switch(mgr, hospital, i);
            if (status != ENGINE_RESULT_OK) { return status; }
        } else {
            mgr->switch_positions[i] = vec3_create(FPS_ROOM_LIGHT_F32_ZERO, FPS_ROOM_LIGHT_SWITCH_HEIGHT, FPS_ROOM_LIGHT_F32_ZERO);
            mgr->switch_half_extents[i] = vec3_create(FPS_ROOM_LIGHT_SWITCH_HALF_WIDTH,
                FPS_ROOM_LIGHT_SWITCH_HALF_HEIGHT, FPS_ROOM_LIGHT_SWITCH_HALF_DEPTH);
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_room_light_toggle(
    FpsRoomLightManager *mgr,
    uint32_t room_index,
    bool *out_new_state)
{
    if (mgr == NULL || room_index >= mgr->room_count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    mgr->is_lit[room_index] = !mgr->is_broken[room_index] && !mgr->is_lit[room_index];
    mgr->ambient[room_index] = mgr->is_lit[room_index] ? FPS_ROOM_LIGHT_LIT_AMBIENT : FPS_ROOM_LIGHT_DARK_AMBIENT;
    if (out_new_state != NULL) {
        *out_new_state = mgr->is_lit[room_index];
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_room_light_set(
    FpsRoomLightManager *mgr,
    uint32_t room_index,
    bool is_lit)
{
    if (mgr == NULL || room_index >= mgr->room_count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    mgr->is_lit[room_index] = is_lit && !mgr->is_broken[room_index];
    mgr->ambient[room_index] = mgr->is_lit[room_index] ? FPS_ROOM_LIGHT_LIT_AMBIENT : FPS_ROOM_LIGHT_DARK_AMBIENT;
    return ENGINE_RESULT_OK;
}

bool fps_room_light_is_lit(
    const FpsRoomLightManager *mgr,
    uint32_t room_index)
{
    if (mgr == NULL || room_index >= mgr->room_count) {
        return true;
    }
    return mgr->is_lit[room_index] && !mgr->is_broken[room_index];
}

float fps_room_light_get_ambient(
    const FpsRoomLightManager *mgr,
    uint32_t room_index)
{
    if (mgr == NULL || room_index >= mgr->room_count) {
        return FPS_ROOM_LIGHT_DEFAULT_AMBIENT;
    }
    return fps_room_light_is_lit(mgr, room_index) ? mgr->ambient[room_index] : FPS_ROOM_LIGHT_DARK_AMBIENT;
}

EngineResult fps_room_light_update(
    FpsRoomLightManager *mgr,
    float delta_time)
{
    if (mgr == NULL || !isfinite(delta_time) || delta_time < FPS_ROOM_LIGHT_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = INDEX_FIRST; i < mgr->room_count; ++i) {
        float target = fps_room_light_is_lit(mgr, i) ?
            FPS_ROOM_LIGHT_LIT_AMBIENT : FPS_ROOM_LIGHT_DARK_AMBIENT;
        mgr->ambient[i] = target;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_room_light_find_switch(
    const FpsRoomLightManager *mgr,
    Vec3 player_pos,
    float reach,
    uint32_t *out_room_index,
    bool *out_found)
{
    if (mgr == NULL || out_room_index == NULL || out_found == NULL || reach <= FPS_ROOM_LIGHT_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float reach_sq = reach * reach;
    for (uint32_t i = INDEX_FIRST; i < mgr->room_count; ++i) {
        float dist_sq = vec3_distance_sq(player_pos, mgr->switch_positions[i]);
        if (dist_sq <= reach_sq) {
            *out_room_index = i;
            *out_found = true;
            return ENGINE_RESULT_OK;
        }
    }
    *out_found = false;
    return ENGINE_RESULT_OK;
}

EngineResult fps_room_light_evaluate_focus(
    const FpsRoomLightManager *mgr,
    const struct FpsInteractionFocusConfig *config,
    const struct FpsPlayer *player,
    struct FpsInteractionFocus *out_focus)
{
    if (mgr == NULL || config == NULL || player == NULL || out_focus == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(out_focus, (int)U32_ZERO, sizeof(*out_focus));
    uint32_t room_idx = U32_ZERO;
    bool found = false;
    Vec3 eye = vec3_create(player->position.x, player->position.y + player->current_eye_height, player->position.z);
    EngineResult status = fps_room_light_find_switch(mgr, eye, config->reach_distance, &room_idx, &found);
    if (status != ENGINE_RESULT_OK || !found) { return ENGINE_RESULT_OK; }

    float yr = math_deg_to_rad_f32(player->yaw_degrees);
    float pr = math_deg_to_rad_f32(player->pitch_degrees);
    Vec3 fwd = vec3_normalize(vec3_create(sinf(yr) * cosf(pr), -sinf(pr), cosf(yr) * cosf(pr)));
    Vec3 sw_pos = mgr->switch_positions[room_idx];
    Vec3 to_sw = vec3_sub(sw_pos, eye);
    float dist = vec3_length(to_sw);
    if (dist <= FPS_ROOM_LIGHT_EPSILON || dist > config->reach_distance) { return ENGINE_RESULT_OK; }

    float dot = vec3_dot(fwd, vec3_scale(to_sw, FPS_ROOM_LIGHT_F32_ONE / dist));
    float cos_cone = cosf(math_deg_to_rad_f32(config->cone_half_angle_degrees));
    if (dot < cos_cone) { return ENGINE_RESULT_OK; }

    *out_focus = (FpsInteractionFocus){
        .has_focus = true,
        .target_kind = (uint32_t)FPS_FOCUS_TARGET_LIGHT_SWITCH,
        .target_index = room_idx,
        .target_generation = U32_ONE,
        .persistent_id = (uint32_t)(FPS_PERSISTENT_ID_PROP_BASE + room_idx),
        .action_kind = (uint32_t)FPS_INTERACT_ACTION_LIGHT_TOGGLE,
        .reason_code = (uint32_t)FPS_INTERACT_REASON_OK,
        .socket_id = U32_ZERO,
        .is_available = true,
        .target_point = sw_pos,
        .distance = dist,
        .score = dist,
        .linger_timer = config->linger_seconds
    };
    return ENGINE_RESULT_OK;
}
