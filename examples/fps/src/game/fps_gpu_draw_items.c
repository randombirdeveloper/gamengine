#include "game/fps_gpu_draw_items.h"
#include "core/core_defs.h"
#include "game/fps_gpu_draw.h"
#include "game/fps_gpu_draw_items_defs.h"
#include "game/fps_weapon_pickups_defs.h"
#include "math/mat4.h"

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
    return ENGINE_RESULT_OK;
}
