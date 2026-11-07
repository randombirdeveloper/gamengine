#include "game/fps_ceiling_light.h"
#include "game/fps_ceiling_light_defs.h"
#include <math.h>
#include "core/core_defs.h"

EngineResult fps_ceiling_light_configure(
    FpsRoomLightManager *manager, const FpsHospital *hospital, const FpsRenderSettings *settings)
{
    if (manager == NULL || hospital == NULL || settings == NULL || manager->room_count > FPS_ROOM_LIGHT_COUNT ||
        !isfinite(settings->ceiling_lamp_dimensions.x) || !isfinite(settings->ceiling_lamp_dimensions.y) ||
        !isfinite(settings->ceiling_lamp_dimensions.z) || settings->ceiling_lamp_dimensions.x <= FPS_F32_ZERO ||
        settings->ceiling_lamp_dimensions.y <= FPS_F32_ZERO || settings->ceiling_lamp_dimensions.z <= settings->ceiling_lamp_dimensions.y ||
        settings->ceiling_lamp_dimensions.x <= settings->ceiling_lamp_dimensions.y) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    manager->lamp_half_extents = vec3_scale(settings->ceiling_lamp_dimensions, FPS_F32_HALF);
    for (uint32_t room = U32_ZERO; room < manager->room_count; room += U32_ONE) {
        if (settings->ceiling_lamp_dimensions.y >= hospital->rooms[room].extents.y ||
            manager->lamp_half_extents.x >= hospital->rooms[room].extents.x ||
            manager->lamp_half_extents.z >= hospital->rooms[room].extents.z) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
        manager->lamp_positions[room] = hospital->rooms[room].center;
        manager->lamp_positions[room].y = hospital->rooms[room].extents.y - manager->lamp_half_extents.y;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_ceiling_light_break(FpsRoomLightManager *manager, uint32_t room_index)
{
    if (manager == NULL || room_index >= manager->room_count || room_index >= FPS_ROOM_LIGHT_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    manager->is_broken[room_index] = true;
    return fps_room_light_set(manager, room_index, false);
}

EngineResult fps_ceiling_light_trace(
    const FpsRoomLightManager *manager, Ray3 ray, float maximum, FpsSurfaceHit *in_out_hit)
{
    if (manager == NULL || in_out_hit == NULL || manager->room_count > FPS_ROOM_LIGHT_COUNT ||
        !isfinite(maximum) || maximum <= FPS_F32_ZERO || !isfinite(ray.origin.x) || !isfinite(ray.origin.y) ||
        !isfinite(ray.origin.z) || !isfinite(vec3_length_sq(ray.direction)) ||
        vec3_length_sq(ray.direction) <= MATH_EPSILON_F32) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (manager->lamp_half_extents.y <= FPS_F32_ZERO) { return ENGINE_RESULT_OK; }
    ray = ray3_create(ray.origin, ray.direction);
    for (uint32_t room = U32_ZERO; room < manager->room_count; room += U32_ONE) {
        if (manager->is_broken[room]) { continue; }
        AABB3 bounds = aabb3_from_center_extents(manager->lamp_positions[room], manager->lamp_half_extents);
        bounds.min.y -= manager->lamp_half_extents.y * FPS_F32_HALF;
        Ray3AabbContact contact = {0};
        if (!ray3_intersect_aabb_contact(ray, bounds, true, &contact) || contact.entry < DOUBLE_ZERO) { continue; }
        float distance = (float)contact.entry;
        if (distance > maximum || (in_out_hit->hit && distance >= in_out_hit->distance)) { continue; }
        FpsWorldSurface surface = {0};
        surface.kind = FPS_SURFACE_LIGHT;
        surface.material = FPS_MATERIAL_METAL;
        surface.bounds = bounds;
        surface.local_bounds = aabb3_from_center_extents(vec3_zero(), aabb3_half_extents(bounds));
        surface.transform = mat4_from_translation(aabb3_center(bounds));
        surface.receiver = (FpsObjectRef){FPS_SURFACE_LIGHT, room, U32_ONE, U32_ZERO};
        *in_out_hit = (FpsSurfaceHit){.hit = true, .distance = distance, .position = ray3_at(ray, distance),
            .normal = contact.normal, .surface = surface};
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_ceiling_light_save(const FpsRoomLightManager *manager, GameSaveData *save)
{
    if (manager == NULL || save == NULL || manager->room_count > FPS_ROOM_LIGHT_COUNT ||
        save->destroyed_obstacle_count > GAME_SAVE_MAX_DESTROYED_OBJS) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    uint32_t required = U32_ZERO;
    for (uint32_t room = U32_ZERO; room < manager->room_count; room += U32_ONE) {
        if (manager->is_broken[room]) { required += U32_ONE; }
    }
    if (required > GAME_SAVE_MAX_DESTROYED_OBJS - save->destroyed_obstacle_count) { return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED; }
    for (uint32_t room = U32_ZERO; room < manager->room_count; room += U32_ONE) {
        if (manager->is_broken[room]) {
            save->destroyed_obstacles[save->destroyed_obstacle_count] = FPS_PERSISTENT_ID_CEILING_LIGHT_BASE + room;
            save->destroyed_obstacle_count += U32_ONE;
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_ceiling_light_load(FpsRoomLightManager *manager, const GameSaveData *save)
{
    if (manager == NULL || save == NULL || manager->room_count > FPS_ROOM_LIGHT_COUNT ||
        save->destroyed_obstacle_count > GAME_SAVE_MAX_DESTROYED_OBJS) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    for (uint32_t index = U32_ZERO; index < save->destroyed_obstacle_count; index += U32_ONE) {
        uint32_t identity = save->destroyed_obstacles[index];
        if (identity < FPS_PERSISTENT_ID_CEILING_LIGHT_BASE || identity >= FPS_PERSISTENT_ID_CEILING_LIGHT_BASE + manager->room_count) { continue; }
        EngineResult status = fps_ceiling_light_break(manager, identity - FPS_PERSISTENT_ID_CEILING_LIGHT_BASE);
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    return ENGINE_RESULT_OK;
}
