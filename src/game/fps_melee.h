#ifndef GAME_FPS_MELEE_H
#define GAME_FPS_MELEE_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_hospital.h"
#include "game/fps_melee_defs.h"
#include "game/fps_monster.h"
#include "game/fps_player.h"
#include "math/vec3.h"

typedef struct FpsMeleeHit {
    uint32_t monster_index;
    uint32_t damage;
    bool is_backstab;
    Vec3 hit_position;
    Vec3 hit_normal;
} FpsMeleeHit;

typedef struct FpsMeleeState {
    uint32_t attack_id;
    uint32_t phase;
    float timer;
    float windup_duration;
    float active_duration;
    float recovery_duration;
    Vec3 prev_tip;
    Vec3 prev_root;
    bool has_prev_pose;
    uint32_t hit_count;
    uint32_t hit_targets[FPS_MELEE_MAX_TARGETS];
} FpsMeleeState;

ENGINE_NODISCARD EngineResult fps_melee_init(
    FpsMeleeState *melee);

ENGINE_NODISCARD EngineResult fps_melee_start_attack(
    FpsMeleeState *melee,
    uint32_t *out_audio_event);

ENGINE_NODISCARD EngineResult fps_melee_cancel(
    FpsMeleeState *melee);

ENGINE_NODISCARD EngineResult fps_melee_step(
    FpsMeleeState *melee,
    float delta_time,
    const FpsHospital *hospital,
    Vec3 curr_root,
    Vec3 curr_tip,
    const FpsPlayer *player,
    const FpsMonster *monsters,
    size_t monster_count,
    uint32_t backstab_dmg,
    uint32_t slash_dmg,
    uint32_t *out_audio_event,
    FpsMeleeHit *out_hits,
    size_t *out_hit_count);

#endif
