#include "game/fps_room_light.h"
#include <string.h>
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_interaction_focus.h"
#include "game/fps_interaction_focus_defs.h"
#include "game/fps_player.h"
#include "game/fps_scene_bindings_defs.h"
#include "math/scalar_ops.h"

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
        if (hospital != NULL && i < FPS_HOSPITAL_ROOM_COUNT && i < FPS_HOSPITAL_DOOR_COUNT) {
            Vec3 dp = hospital->doors[i].position;
            Vec3 c = hospital->rooms[i].center;
            float dir_x = (c.x - dp.x) > FPS_ROOM_LIGHT_F32_ZERO ? FPS_ROOM_LIGHT_F32_ONE : -FPS_ROOM_LIGHT_F32_ONE;
            float dir_z = (c.z - dp.z) > FPS_ROOM_LIGHT_F32_ZERO ? FPS_ROOM_LIGHT_F32_ONE : -FPS_ROOM_LIGHT_F32_ONE;
            if (fabsf(c.x - dp.x) > fabsf(c.z - dp.z)) {
                mgr->switch_positions[i] = vec3_create(dp.x + dir_x * 0.5f, 1.4f, dp.z + 1.2f);
            } else {
                mgr->switch_positions[i] = vec3_create(dp.x + 1.2f, 1.4f, dp.z + dir_z * 0.5f);
            }
        } else if (hospital != NULL && i < FPS_HOSPITAL_ROOM_COUNT) {
            Vec3 c = hospital->rooms[i].center;
            Vec3 e = hospital->rooms[i].extents;
            mgr->switch_positions[i] = vec3_create(c.x - e.x + FPS_ROOM_LIGHT_F32_ONE, 1.4f, c.z);
        } else {
            mgr->switch_positions[i] = vec3_create(FPS_ROOM_LIGHT_F32_ZERO, 1.4f, FPS_ROOM_LIGHT_F32_ZERO);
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
    mgr->is_lit[room_index] = !mgr->is_lit[room_index];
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
    mgr->is_lit[room_index] = is_lit;
    return ENGINE_RESULT_OK;
}

bool fps_room_light_is_lit(
    const FpsRoomLightManager *mgr,
    uint32_t room_index)
{
    if (mgr == NULL || room_index >= mgr->room_count) {
        return true;
    }
    return mgr->is_lit[room_index];
}

float fps_room_light_get_ambient(
    const FpsRoomLightManager *mgr,
    uint32_t room_index)
{
    if (mgr == NULL || room_index >= mgr->room_count) {
        return FPS_ROOM_LIGHT_DEFAULT_AMBIENT;
    }
    return mgr->ambient[room_index];
}

EngineResult fps_room_light_update(
    FpsRoomLightManager *mgr,
    float delta_time)
{
    if (mgr == NULL || delta_time < FPS_ROOM_LIGHT_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float rate = FPS_ROOM_LIGHT_TRANSITION_SPEED * delta_time;
    rate = math_clamp_f32(rate, FPS_ROOM_LIGHT_F32_ZERO, FPS_ROOM_LIGHT_F32_ONE);

    for (uint32_t i = INDEX_FIRST; i < mgr->room_count; ++i) {
        float target = mgr->is_lit[i] ?
            FPS_ROOM_LIGHT_LIT_AMBIENT : FPS_ROOM_LIGHT_DARK_AMBIENT;
        mgr->ambient[i] = math_lerp_f32(mgr->ambient[i], target, rate);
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
    memset(out_focus, 0, sizeof(*out_focus));
    uint32_t room_idx = 0;
    bool found = false;
    EngineResult status = fps_room_light_find_switch(mgr, player->position, config->reach_distance, &room_idx, &found);
    if (status != ENGINE_RESULT_OK || !found) { return ENGINE_RESULT_OK; }

    Vec3 eye = vec3_create(player->position.x, player->position.y + player->current_eye_height, player->position.z);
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
