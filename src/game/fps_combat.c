#include "game/fps_combat.h"
#include <math.h>
#include "game/fps_game_defs.h"
#include "game/fps_hospital_geometry.h"
#include "math/scalar_ops.h"

AABB3 fps_combat_monster_bounds(const FpsMonster *monster)
{
    float height = monster->monster_kind == FPS_MONSTER_CRAWLER ? FPS_HEIGHT_CROUCH : FPS_HEIGHT_STAND;
    float radius = monster->monster_kind == FPS_MONSTER_TANK ? FPS_F32_ONE : FPS_F32_HALF;
    Vec3 center = monster->position;
    center.y += height * FPS_F32_HALF;
    return aabb3_from_center_extents(center, vec3_create(radius, height * FPS_F32_HALF, radius));
}

bool fps_combat_monster_back_exposed(const FpsMonster *monster, Vec3 player_position)
{
    Vec3 to_player = vec3_sub(player_position, monster->position);
    to_player.y = FPS_F32_ZERO;
    to_player = vec3_normalize(to_player);
    float yaw = math_deg_to_rad_f32(monster->yaw_degrees);
    Vec3 forward = vec3_create(sinf(yaw), FPS_F32_ZERO, cosf(yaw));
    return vec3_dot(forward, to_player) < -FPS_BACKSTAB_DOT_THRESHOLD;
}

EngineResult fps_combat_trace(const FpsGame *game, FpsCombatHit *out_hit)
{
    if (game == NULL || out_hit == NULL || game->monster_count > FPS_MONSTER_MAX_COUNT ||
        !isfinite(game->player.yaw_degrees) || !isfinite(game->player.pitch_degrees)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsCombatHit hit = {0};
    hit.monster_index = FPS_TARGET_INDEX_NONE;
    float yaw = math_deg_to_rad_f32(game->player.yaw_degrees);
    float pitch = math_deg_to_rad_f32(game->player.pitch_degrees);
    Vec3 origin = game->player.position;
    origin.y += game->player.current_eye_height;
    Ray3 ray = ray3_create(origin, vec3_create(sinf(yaw) * cosf(pitch), -sinf(pitch), cosf(yaw) * cosf(pitch)));
    EngineResult status = fps_hospital_raycast(&game->hospital, ray, FPS_MAX_RAY_DIST_DEFAULT,
        &hit.distance, &hit.blocked_by_world);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    for (uint32_t monster_index = FPS_U32_ZERO; monster_index < game->monster_count; monster_index += FPS_U32_ONE) {
        const FpsMonster *monster = &game->monsters[monster_index];
        float distance = FPS_F32_ZERO;
        if (monster->is_active && ray3_intersect_aabb(ray, fps_combat_monster_bounds(monster), &distance, NULL) && distance < hit.distance) {
            hit.monster_index = (int32_t)monster_index;
            hit.distance = distance;
            hit.is_backstab = fps_combat_monster_back_exposed(monster, game->player.position);
            hit.blocked_by_world = false;
        }
    }
    hit.position = ray3_at(ray, hit.distance);
    *out_hit = hit;
    return ENGINE_RESULT_OK;
}
