#include "game/fps_monster_animation.h"
#include <math.h>
#include <stddef.h>
#include "game/fps_defs.h"
#include "game/fps_ai_perception_defs.h"

EngineResult fps_monster_anim_init(FpsMonsterAnimController *ctrl)
{
    if (ctrl == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    ctrl->anim_state = FPS_MONSTER_ANIM_STATE_IDLE;
    ctrl->previous_state = FPS_MONSTER_ANIM_STATE_IDLE;
    ctrl->previous_time = FPS_MONSTER_ANIM_TIME_ZERO;
    ctrl->anim_time = FPS_MONSTER_ANIM_TIME_ZERO;
    ctrl->attack_marker_time = FPS_MONSTER_ANIM_ATTACK_MARKER_DEFAULT;
    ctrl->attack_duration = FPS_MONSTER_ANIM_ATTACK_DURATION_DEFAULT;
    ctrl->hit_duration = FPS_MONSTER_ANIM_HIT_DURATION_DEFAULT;
    ctrl->death_duration = FPS_MONSTER_ANIM_DEATH_DURATION_DEFAULT;
    ctrl->attack_dealt_damage = false;
    ctrl->death_registered = false;
    return ENGINE_RESULT_OK;
}

EngineResult fps_monster_anim_reset(FpsMonsterAnimController *ctrl)
{
    return fps_monster_anim_init(ctrl);
}

EngineResult fps_monster_anim_set_timing(FpsMonsterAnimController *ctrl, const FpsMonsterAnimationTiming *timing)
{
    if (ctrl == NULL || timing == NULL || !isfinite(timing->attack_marker) ||
        !isfinite(timing->attack_duration) || !isfinite(timing->hit_duration) || !isfinite(timing->death_duration) ||
        timing->attack_marker < FPS_F32_ZERO || timing->attack_marker > timing->attack_duration ||
        timing->attack_duration <= FPS_F32_ZERO || timing->hit_duration <= FPS_F32_ZERO || timing->death_duration <= FPS_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    ctrl->attack_marker_time = timing->attack_marker;
    ctrl->attack_duration = timing->attack_duration;
    ctrl->hit_duration = timing->hit_duration;
    ctrl->death_duration = timing->death_duration;
    return ENGINE_RESULT_OK;
}

EngineResult fps_monster_anim_update(
    FpsMonsterAnimController *ctrl,
    uint32_t ai_state,
    float delta_time,
    bool in_melee_range,
    bool *out_deal_damage,
    bool *out_score_death)
{
    if (ctrl == NULL || out_deal_damage == NULL || out_score_death == NULL ||
        !isfinite(delta_time) || delta_time < FPS_MONSTER_ANIM_TIME_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_deal_damage = false;
    *out_score_death = false;

    if (ai_state == FPS_AI_STATE_DEAD) {
        if (ctrl->anim_state != FPS_MONSTER_ANIM_STATE_DEATH) {
            ctrl->previous_state = ctrl->anim_state;
            ctrl->previous_time = ctrl->anim_time;
            ctrl->anim_state = FPS_MONSTER_ANIM_STATE_DEATH;
            ctrl->anim_time = FPS_MONSTER_ANIM_TIME_ZERO;
        }
        ctrl->anim_time = fminf(ctrl->anim_time + delta_time, ctrl->death_duration);
        if (!ctrl->death_registered) {
            ctrl->death_registered = true;
            *out_score_death = true;
        }
        return ENGINE_RESULT_OK;
    }

    uint32_t target_state = FPS_MONSTER_ANIM_STATE_IDLE;
    if (ai_state == FPS_AI_STATE_CHASE || ai_state == FPS_AI_STATE_PATROL || ai_state == FPS_AI_STATE_INVESTIGATE) {
        target_state = FPS_MONSTER_ANIM_STATE_CHASE;
    } else if (ai_state == FPS_AI_STATE_ATTACK) {
        target_state = FPS_MONSTER_ANIM_STATE_ATTACK;
    } else if (ai_state == FPS_AI_STATE_HURT) {
        target_state = FPS_MONSTER_ANIM_STATE_HIT;
    }

    if (ctrl->anim_state != target_state) {
        ctrl->previous_state = ctrl->anim_state;
        ctrl->previous_time = ctrl->anim_time;
        ctrl->anim_state = target_state;
        ctrl->anim_time = FPS_MONSTER_ANIM_TIME_ZERO;
        if (target_state == FPS_MONSTER_ANIM_STATE_ATTACK) {
            ctrl->attack_dealt_damage = false;
        }
    } else {
        ctrl->anim_time += delta_time;
    }

    if (ctrl->anim_state == FPS_MONSTER_ANIM_STATE_ATTACK) {
        if (!ctrl->attack_dealt_damage && ctrl->anim_time >= ctrl->attack_marker_time) {
            if (in_melee_range) {
                *out_deal_damage = true;
            }
            ctrl->attack_dealt_damage = true;
        }
        if (ctrl->anim_time >= ctrl->attack_duration) {
            ctrl->anim_time = FPS_MONSTER_ANIM_TIME_ZERO;
            ctrl->attack_dealt_damage = false;
        }
    }

    return ENGINE_RESULT_OK;
}
