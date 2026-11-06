#include "game/fps_minimap.h"
#include <string.h>
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_defs.h"
#include "math/scalar_ops.h"

EngineResult fps_minimap_project_point(
    Vec3 world_pos, Vec3 player_pos, float range,
    UiRect map_rect, Vec2 *out_screen_pos, bool *out_in_bounds)
{
    if (out_screen_pos == NULL || out_in_bounds == NULL || range <= FPS_MINIMAP_F32_ZERO ||
        map_rect.width <= FPS_MINIMAP_F32_ZERO || map_rect.height <= FPS_MINIMAP_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    float dx = world_pos.x - player_pos.x;
    float dz = world_pos.z - player_pos.z;
    float nx = dx / range;
    float nz = dz / range;

    float half_dim = map_rect.width * FPS_MINIMAP_F32_HALF;
    float cx = map_rect.x + half_dim;
    float cy = map_rect.y + half_dim;

    float dist_sq = (nx * nx) + (nz * nz);
    bool in_bounds = (dist_sq <= FPS_MINIMAP_F32_ONE);

    if (dist_sq > FPS_MINIMAP_F32_ONE) {
        float inv_dist = FPS_MINIMAP_F32_ONE / sqrtf(dist_sq);
        nx *= inv_dist;
        nz *= inv_dist;
    }

    out_screen_pos->x = cx + (nx * half_dim);
    out_screen_pos->y = cy + (nz * half_dim);
    *out_in_bounds = in_bounds;
    return ENGINE_RESULT_OK;
}

EngineResult fps_minimap_build_frame(
    const FpsRenderSnapshot *s, UiRect bounds, FpsMinimapFrame *out_frame)
{
    if (s == NULL || out_frame == NULL || bounds.width <= FPS_MINIMAP_F32_ZERO || bounds.height <= FPS_MINIMAP_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(out_frame, (int)INDEX_FIRST, sizeof(FpsMinimapFrame));

    out_frame->bounds = bounds;
    out_frame->center = (Vec2){
        bounds.x + (bounds.width * FPS_MINIMAP_F32_HALF),
        bounds.y + (bounds.height * FPS_MINIMAP_F32_HALF)
    };
    out_frame->radius = bounds.width * FPS_MINIMAP_F32_HALF;
    out_frame->player_yaw = math_deg_to_rad_f32(s->player.yaw_degrees);

    for (uint32_t i = INDEX_FIRST; i < s->monster_count && out_frame->blip_count < FPS_MINIMAP_BLIP_MAX_COUNT; ++i) {
        if (!s->monsters[i].is_active || s->monsters[i].health == FPS_U32_ZERO) continue;
        Vec2 sp = {0};
        bool in_bounds = false;
        EngineResult res = fps_minimap_project_point(
            s->monsters[i].position, s->player.position,
            FPS_MINIMAP_RADAR_RADIUS, bounds, &sp, &in_bounds);
        if (engine_result_is_ok(res) && in_bounds) {
            uint32_t idx = out_frame->blip_count;
            out_frame->blips[idx].screen_pos = sp;
            out_frame->blips[idx].kind = FPS_MINIMAP_BLIP_KIND_MONSTER;
            out_frame->blips[idx].subtype = s->monsters[i].monster_kind;
            out_frame->blips[idx].is_visible = true;
            out_frame->blip_count++;
        }
    }

    for (uint32_t i = INDEX_FIRST; i < FPS_WEAPON_PICKUP_CAPACITY && out_frame->blip_count < FPS_MINIMAP_BLIP_MAX_COUNT; ++i) {
        if (!s->weapon_pickups.items[i].is_active) continue;
        Vec2 sp = {0};
        bool in_bounds = false;
        EngineResult res = fps_minimap_project_point(
            s->weapon_pickups.items[i].position, s->player.position,
            FPS_MINIMAP_RADAR_RADIUS, bounds, &sp, &in_bounds);
        if (engine_result_is_ok(res) && in_bounds) {
            uint32_t idx = out_frame->blip_count;
            out_frame->blips[idx].screen_pos = sp;
            out_frame->blips[idx].kind = FPS_MINIMAP_BLIP_KIND_PICKUP;
            out_frame->blips[idx].subtype = s->weapon_pickups.items[i].weapon_type;
            out_frame->blips[idx].is_visible = true;
            out_frame->blip_count++;
        }
    }

    return ENGINE_RESULT_OK;
}
