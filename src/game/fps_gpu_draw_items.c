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
        uint32_t slot = item->kind == FPS_THROWABLE_KIND_GRENADE ? FPS_GPU_GRENADE_SLOT : FPS_GPU_FLASHBANG_SLOT;
        uint32_t color = item->kind == FPS_THROWABLE_KIND_GRENADE ? FPS_GPU_GRENADE_COLOR : FPS_GPU_FLASH_COLOR;
        float scale = game->throwables.tuning.model_scale;
        Mat4 model = mat4_from_trs(item->position, item->rotation, vec3_create(scale, scale, scale));
        EngineResult status = fps_gpu_draw_mesh(view, slot, model, color);
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    for (uint32_t index = FPS_U32_ZERO; index < FPS_WEAPON_PICKUP_CAPACITY; index += FPS_U32_ONE) {
        const FpsWeaponPickup *pickup = &game->weapon_pickups.items[index];
        if (!pickup->is_active || pickup->weapon_type >= FPS_WEAPON_COUNT) { continue; }
        float scale = FPS_WEAPON_PICKUP_MODEL_SCALE;
        Quat rotation = quat_from_euler(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_HALF);
        Mat4 model = mat4_from_trs(pickup->position, rotation, vec3_create(scale, scale, scale));
        EngineResult status = fps_gpu_draw_mesh(view, FPS_GPU_WEAPON_START + pickup->weapon_type,
            model, FPS_GPU_PICKUP_COLOR);
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    return ENGINE_RESULT_OK;
}
