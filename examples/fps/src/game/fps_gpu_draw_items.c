#include "game/fps_gpu_draw_items.h"
#include <math.h>
#include "game/fps_build_placement.h"
#include "game/fps_build_fragments.h"
#include "core/core_defs.h"
#include "game/fps_build_wall.h"
#include "game/fps_build_wall_defs.h"
#include "game/fps_gpu_draw.h"
#include "game/fps_gpu_draw_items_defs.h"
#include "game/fps_surface_query.h"
#include "game/fps_weapon_pickups_defs.h"
#include "math/mat4.h"
#include "math/ray3.h"
#include "math/scalar_ops.h"

EngineResult fps_gpu_draw_items(FpsGpuView *view, const FpsRenderSnapshot *game)
{
    if (view == NULL || game == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    for (uint32_t index = FPS_U32_ZERO; index < FPS_THROWABLE_CAPACITY; index += FPS_U32_ONE) {
        const FpsThrowable *item = &game->throwables.items[index];
        if (!item->is_active) { continue; }
        uint32_t slot = FPS_GPU_FLASHBANG_SLOT;
        uint32_t color = FPS_GPU_FLASH_COLOR;
        float scale = game->throwables.tuning.model_scale;
        if (item->kind == FPS_THROWABLE_KIND_GRENADE) {
            slot = FPS_GPU_GRENADE_SLOT;
            color = FPS_GPU_GRENADE_COLOR;
        } else if (item->kind == FPS_THROWABLE_KIND_SMOKE) {
            slot = FPS_GPU_FLASHBANG_SLOT;
            color = FPS_GPU_SMOKE_COLOR;
        } else if (item->kind == FPS_THROWABLE_KIND_ROCK) {
            slot = FPS_GPU_CUBE_SLOT;
            color = FPS_GPU_ROCK_COLOR;
            scale = FPS_GPU_ROCK_SCALE;
        } else if (item->kind == FPS_THROWABLE_KIND_WEAPON) {
            uint32_t wtype = item->weapon_type < FPS_WEAPON_COUNT ? item->weapon_type : FPS_U32_ZERO;
            slot = FPS_GPU_WEAPON_START + wtype;
            color = FPS_GPU_PICKUP_COLOR;
            scale = FPS_WEAPON_PICKUP_MODEL_SCALE;
        }
        Mat4 model = mat4_from_trs(item->position, item->rotation, vec3_create(scale, scale, scale));
        EngineResult status = fps_gpu_draw_mesh(view, slot, model, color);
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    for (uint32_t index = FPS_U32_ZERO; index < FPS_THROWABLE_SMOKE_CLOUD_CAPACITY; index += FPS_U32_ONE) {
        const FpsSmokeCloud *cloud = &game->throwables.clouds[index];
        if (!cloud->is_active || cloud->radius <= FPS_F32_ZERO) { continue; }
        float diameter = cloud->radius * FPS_F32_TWO;
        Mat4 model = mat4_from_trs(cloud->position, quat_identity(), vec3_create(diameter, cloud->radius, diameter));
        EngineResult status = fps_gpu_draw_mesh(view, FPS_GPU_CUBE_SLOT, model, FPS_GPU_SMOKE_CLOUD_COLOR);
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    for (uint32_t index = FPS_U32_ZERO; index < FPS_WEAPON_PICKUP_CAPACITY; index += FPS_U32_ONE) {
        const FpsWeaponPickup *pickup = &game->weapon_pickups.items[index];
        if (!pickup->is_active || (!pickup->is_rock && pickup->weapon_type >= FPS_WEAPON_COUNT)) { continue; }
        uint32_t slot = pickup->is_rock ? FPS_GPU_CUBE_SLOT : (FPS_GPU_WEAPON_START + pickup->weapon_type);
        uint32_t color = pickup->is_rock ? FPS_GPU_ROCK_COLOR : FPS_GPU_PICKUP_COLOR;
        float scale = pickup->is_rock ? FPS_GPU_ROCK_SCALE : FPS_WEAPON_PICKUP_MODEL_SCALE;
        Quat rotation = quat_from_euler(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_HALF);
        Mat4 model = mat4_from_trs(pickup->position, rotation, vec3_create(scale, scale, scale));
        EngineResult status = fps_gpu_draw_mesh(view, slot, model, color);
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    for (uint32_t index = FPS_U32_ZERO; index < FPS_BUILD_WALL_CAPACITY; index += FPS_U32_ONE) {
        const FpsBuildWall *wall = &game->build_walls.walls[index];
        if (!wall->is_active && wall->collapse_seconds <= FPS_F32_ZERO) { continue; }
        if (wall->is_active && wall->health == wall->max_health) {
            Quat rotation = quat_from_euler(FPS_F32_ZERO, math_deg_to_rad_f32(wall->yaw_degrees), FPS_F32_ZERO);
            Mat4 model = mat4_from_trs(wall->position, rotation,
                vec3_create(FPS_BUILD_WALL_WIDTH, FPS_BUILD_WALL_HEIGHT, FPS_BUILD_WALL_THICKNESS));
            EngineResult status = fps_gpu_draw_mesh(view, FPS_GPU_CUBE_SLOT, model, fps_build_wall_get_color(wall));
            if (status != ENGINE_RESULT_OK) { return status; }
            continue;
        }
        for (uint32_t fragment = U32_ZERO; fragment < FPS_BUILD_FRAGMENT_COUNT; fragment += U32_ONE) {
            FpsBuildFragment piece = {0};
            EngineResult status = fps_build_fragments_query(&game->build_walls, index, fragment, &piece);
            if (status != ENGINE_RESULT_OK) { return status; }
            if (!piece.visible) { continue; }
            Mat4 model = mat4_from_trs(piece.position, piece.rotation, piece.scale);
            status = fps_gpu_draw_mesh(view, FPS_GPU_CUBE_SLOT, model, piece.color);
            if (status != ENGINE_RESULT_OK) { return status; }
        }
    }
    if (game->is_carrying_cube || game->throwables.inventory[FPS_THROWABLE_KIND_ROCK] > FPS_U32_ZERO) {
        float yaw_rad = math_deg_to_rad_f32(game->player.yaw_degrees);
        FpsBuildPlacementRequest request = {&game->hospital, &game->build_walls, &game->player, game->build_walls.placement_distance};
        Vec3 preview_pos = vec3_zero();
        bool valid = false;
        EngineResult query_status = fps_build_placement_query(&request, &preview_pos, &valid);
        if (query_status != ENGINE_RESULT_OK) { return ENGINE_RESULT_OK; }
        Quat rotation = quat_from_euler(FPS_F32_ZERO, yaw_rad, FPS_F32_ZERO);
        Vec3 right = vec3_create(cosf(yaw_rad), FPS_F32_ZERO, -sinf(yaw_rad));
        for (uint32_t edge = U32_ZERO; edge < FPS_BUILD_PREVIEW_EDGE_COUNT; edge += U32_ONE) {
            bool vertical = edge < U32_TWO;
            float sign = edge % U32_TWO == U32_ZERO ? -FPS_F32_ONE : FPS_F32_ONE;
            Vec3 offset = vertical ? vec3_scale(right, sign * FPS_BUILD_WALL_WIDTH * FPS_F32_HALF) :
                vec3_create(FPS_F32_ZERO, sign * FPS_BUILD_WALL_HEIGHT * FPS_F32_HALF, FPS_F32_ZERO);
            Vec3 size = vertical ? vec3_create(FPS_BUILD_PREVIEW_SCALE, FPS_BUILD_WALL_HEIGHT, FPS_BUILD_PREVIEW_SCALE) :
                vec3_create(FPS_BUILD_WALL_WIDTH, FPS_BUILD_PREVIEW_SCALE, FPS_BUILD_PREVIEW_SCALE);
            Mat4 model = mat4_from_trs(vec3_add(preview_pos, offset), rotation, size);
            EngineResult status = fps_gpu_draw_mesh(view, FPS_GPU_CUBE_SLOT, model, valid ? FPS_GPU_BUILD_PREVIEW_COLOR : FPS_GPU_BUILD_PREVIEW_INVALID_COLOR);
            if (status != ENGINE_RESULT_OK) { return status; }
        }
    }
    return ENGINE_RESULT_OK;
}
