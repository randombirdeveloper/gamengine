#include "game/fps_build_placement.h"
#include <math.h>
#include "game/fps_game.h"
#include "core/core_defs.h"
#include "game/fps_surface_query.h"
#include "game/fps_hospital_motion.h"
#include "math/scalar_ops.h"

static bool overlaps_world(const FpsBuildPlacementRequest *request, Vec3 center, Vec3 right)
{
    for (uint32_t sample = U32_ZERO; sample <= FPS_BUILD_PLACEMENT_SAMPLES; sample += U32_ONE) {
        float offset = ((float)sample / (float)FPS_BUILD_PLACEMENT_SAMPLES - FPS_F32_HALF) * FPS_BUILD_WALL_WIDTH;
        Vec3 point = vec3_add(center, vec3_scale(right, offset));
        Vec3 resolved = point;
        engine_result_ignore(fps_hospital_check_wall_collision(request->hospital, point,
            FPS_BUILD_WALL_THICKNESS * FPS_F32_HALF, &resolved));
        if (vec3_distance(point, resolved) > FPS_BUILD_WALL_COLLISION_EPSILON) { return true; }
        engine_result_ignore(fps_build_wall_resolve_collision(request->walls, point,
            FPS_BUILD_WALL_THICKNESS * FPS_F32_HALF, &resolved));
        if (vec3_distance(point, resolved) > FPS_BUILD_WALL_COLLISION_EPSILON) { return true; }
    }
    return false;
}

EngineResult fps_build_placement_query(
    const FpsBuildPlacementRequest *request, Vec3 *out_position, bool *out_valid)
{
    if (request == NULL || request->hospital == NULL || request->walls == NULL || request->player == NULL ||
        out_position == NULL || out_valid == NULL || !isfinite(request->distance) || request->distance <= FPS_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_valid = false;
    float yaw = math_deg_to_rad_f32(request->player->yaw_degrees);
    float pitch = math_deg_to_rad_f32(request->player->pitch_degrees);
    Vec3 forward = vec3_create(sinf(yaw), FPS_F32_ZERO, cosf(yaw));
    Vec3 direction = vec3_create(forward.x * cosf(pitch), -sinf(pitch), forward.z * cosf(pitch));
    Vec3 eye = request->player->position;
    eye.y += request->player->current_eye_height;
    Ray3 ray = ray3_create(eye, direction);
    float distance = request->distance;
    FpsSurfaceHit hit = {0};
    EngineResult status = fps_surface_query_ray(request->hospital, ray, distance, &hit);
    if (status != ENGINE_RESULT_OK) { return status; }
    if (hit.hit) { distance = fmaxf(FPS_F32_ZERO, hit.distance - FPS_BUILD_WALL_THICKNESS); }
    float wall_distance = distance;
    if (distance > FPS_F32_ZERO && fps_build_wall_raycast(request->walls, ray, distance, &wall_distance, NULL) == ENGINE_RESULT_OK) {
        distance = fmaxf(FPS_F32_ZERO, wall_distance - FPS_BUILD_WALL_THICKNESS);
    }
    Vec3 position = vec3_add(eye, vec3_scale(direction, distance));
    position.y = request->player->position.y + FPS_BUILD_WALL_SPAWN_OFFSET_Y;
    *out_position = position;
    Vec3 relative = vec3_sub(position, request->player->position);
    float clearance = fabsf(vec3_dot(relative, forward));
    if (clearance <= FPS_BUILD_WALL_THICKNESS + FPS_F32_HALF) { return ENGINE_RESULT_OK; }
    Vec3 right = vec3_create(cosf(yaw), FPS_F32_ZERO, -sinf(yaw));
    *out_valid = !overlaps_world(request, position, right) && request->walls->active_count < FPS_BUILD_WALL_CAPACITY;
    return ENGINE_RESULT_OK;
}

EngineResult fps_build_placement_try(FpsGame *game, bool *out_placed)
{
    if (game == NULL || out_placed == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_placed = false;
    if (game->throwables.inventory[FPS_THROWABLE_KIND_ROCK] == U32_ZERO) { return ENGINE_RESULT_OK; }
    FpsBuildPlacementRequest request = {&game->hospital, &game->build_walls, &game->player, game->build_walls.placement_distance};
    Vec3 position = vec3_zero();
    bool valid = false;
    EngineResult status = fps_build_placement_query(&request, &position, &valid);
    if (status != ENGINE_RESULT_OK || !valid) { return status; }
    position.y -= FPS_BUILD_WALL_SPAWN_OFFSET_Y;
    status = fps_build_wall_spawn(&game->build_walls, position, game->player.yaw_degrees, NULL);
    if (status != ENGINE_RESULT_OK) { return status; }
    game->throwables.inventory[FPS_THROWABLE_KIND_ROCK] -= U32_ONE;
    game->hospital.nav_revision += U32_ONE;
    for (uint32_t index = U32_ZERO; index < game->physical_carrying.count; index += U32_ONE) {
        FpsPhysicalObject *object = &game->physical_carrying.objects[index];
        if (object->carrier_actor_id == U32_ONE && object->is_valid) {
            object->carrier_actor_id = FPS_PHYSICAL_ACTOR_NONE;
            object->is_valid = false;
            break;
        }
    }
    *out_placed = true;
    return ENGINE_RESULT_OK;
}
