#include "game/fps_room_light.h"
#include <string.h>
#include <math.h>
#include "core/core_defs.h"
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
        if (hospital != NULL && i < FPS_HOSPITAL_ROOM_COUNT) {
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
