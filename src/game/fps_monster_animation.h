#ifndef GAME_FPS_MONSTER_ANIMATION_H
#define GAME_FPS_MONSTER_ANIMATION_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_monster_animation_defs.h"

typedef struct FpsMonsterAnimationTiming {
    float attack_marker;
    float attack_duration;
    float hit_duration;
    float death_duration;
} FpsMonsterAnimationTiming;

typedef struct FpsMonsterAnimController {
    uint32_t anim_state;
    uint32_t previous_state;
    float previous_time;
    float anim_time;
    float attack_marker_time;
    float attack_duration;
    float hit_duration;
    float death_duration;
    bool attack_dealt_damage;
    bool death_registered;
} FpsMonsterAnimController;

ENGINE_NODISCARD EngineResult fps_monster_anim_init(
    FpsMonsterAnimController *ctrl);

ENGINE_NODISCARD EngineResult fps_monster_anim_update(
    FpsMonsterAnimController *ctrl,
    uint32_t ai_state,
    float delta_time,
    bool in_melee_range,
    bool *out_deal_damage,
    bool *out_score_death);

ENGINE_NODISCARD EngineResult fps_monster_anim_reset(
    FpsMonsterAnimController *ctrl);
ENGINE_NODISCARD EngineResult fps_monster_anim_set_timing(FpsMonsterAnimController *ctrl, const FpsMonsterAnimationTiming *timing);

#endif
