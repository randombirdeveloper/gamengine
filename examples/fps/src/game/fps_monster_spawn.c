#include "game/fps_monster_spawn.h"
#include <math.h>
#include "core/core_defs.h"
EngineResult fps_monster_spawn(FpsGame *game, FpsMonster *out_monster, const FpsMonsterSpawnRequest *request)
{
    if (game == NULL || out_monster == NULL || request == NULL || request->kind >= FPS_MONSTER_KIND_COUNT ||
        !isfinite(request->position.x) || !isfinite(request->position.y) || !isfinite(request->position.z) ||
        !isfinite(request->patrol_radius) || request->patrol_radius < FPS_F32_ZERO) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    FpsMonster monster = {0};
    EngineResult status = fps_monster_init(&monster, request->kind, request->position, request->patrol_radius);
    if (status == ENGINE_RESULT_OK && game->has_animation_timing) {
        status = fps_monster_anim_set_timing(&monster.anim_ctrl, &game->animation_timing);
    }
    if (status != ENGINE_RESULT_OK) { return status; }
    game->next_monster_generation = game->next_monster_generation == UINT32_MAX ? U32_ONE : game->next_monster_generation + U32_ONE;
    monster.generation = game->next_monster_generation;
    *out_monster = monster;
    return ENGINE_RESULT_OK;
}
