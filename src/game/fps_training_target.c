#include "game/fps_training_target.h"
#include "core/core_defs.h"
#include "game/fps_monster_defs.h"
#include "game/fps_training_target_defs.h"

EngineResult fps_training_target_init(
    FpsMonster *out_monster,
    Vec3 spawn_position,
    uint32_t health)
{
    if (out_monster == NULL || health == FPS_U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_monster = (FpsMonster)CORE_ZERO_INIT;
    out_monster->generation = FPS_U32_ONE;
    out_monster->monster_kind = FPS_MONSTER_ZOMBIE;
    out_monster->role = FPS_MONSTER_ROLE_TRAINING;
    out_monster->position = spawn_position;
    out_monster->patrol_origin = spawn_position;
    out_monster->health = health;
    out_monster->max_health = health;
    out_monster->is_active = true;
    out_monster->ai_state = FPS_AI_STATE_IDLE;
    return ENGINE_RESULT_OK;
}

EngineResult fps_training_target_reset(FpsMonster *monster)
{
    if (monster == NULL || monster->role != FPS_MONSTER_ROLE_TRAINING || monster->max_health == FPS_U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    monster->health = monster->max_health;
    monster->is_active = true;
    monster->ai_state = FPS_AI_STATE_IDLE;
    monster->attack_timer = FPS_F32_ZERO;
    monster->state_timer = FPS_F32_ZERO;
    return ENGINE_RESULT_OK;
}
