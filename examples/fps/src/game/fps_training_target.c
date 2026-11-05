#include "game/fps_training_target.h"
#include <math.h>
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
    EngineResult status = fps_monster_init(out_monster, FPS_MONSTER_ZOMBIE, spawn_position, FPS_F32_ZERO);
    if (status != ENGINE_RESULT_OK) { return status; }
    return fps_training_target_configure(out_monster, FPS_U32_ZERO, health);
}

EngineResult fps_training_target_configure(FpsMonster *monster, uint32_t persistent_id, uint32_t health)
{
    if (monster == NULL || monster->generation == FPS_U32_ZERO || health == FPS_U32_ZERO) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    monster->persistent_id = persistent_id;
    monster->role = FPS_MONSTER_ROLE_TRAINING;
    monster->health = health;
    monster->max_health = health;
    monster->is_active = true;
    monster->ai_state = FPS_AI_STATE_IDLE;
    monster->move_speed = FPS_F32_ZERO;
    monster->damage = FPS_U32_ZERO;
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
    monster->generation = monster->generation == UINT32_MAX ? FPS_U32_ONE : monster->generation + FPS_U32_ONE;
    monster->last_hit_shot_id = U64_ZERO;
    monster->last_hit_attack_id = U32_ZERO;
    FpsMonsterAnimController animation = {0};
    EngineResult status = fps_monster_anim_init(&animation);
    if (status != ENGINE_RESULT_OK) { return status; }
    animation.attack_marker_time = monster->anim_ctrl.attack_marker_time;
    animation.attack_duration = monster->anim_ctrl.attack_duration;
    animation.hit_duration = monster->anim_ctrl.hit_duration;
    animation.death_duration = monster->anim_ctrl.death_duration;
    monster->anim_ctrl = animation;
    return ENGINE_RESULT_OK;
}

EngineResult fps_training_target_step(FpsMonster *monster, float delta_time)
{
    if (monster == NULL || monster->role != FPS_MONSTER_ROLE_TRAINING || !isfinite(delta_time) || delta_time < FPS_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (monster->ai_state == FPS_AI_STATE_HURT) {
        monster->state_timer += delta_time;
        if (monster->state_timer >= monster->anim_ctrl.hit_duration) {
            monster->state_timer = FPS_F32_ZERO;
            monster->ai_state = FPS_AI_STATE_IDLE;
        }
    }
    bool unused_damage = false;
    bool unused_score = false;
    return fps_monster_anim_update(&monster->anim_ctrl, monster->ai_state, delta_time, false, &unused_damage, &unused_score);
}
