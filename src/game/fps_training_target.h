#ifndef GAME_FPS_TRAINING_TARGET_H
#define GAME_FPS_TRAINING_TARGET_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_monster.h"

ENGINE_NODISCARD EngineResult fps_training_target_init(
    FpsMonster *out_monster,
    Vec3 spawn_position,
    uint32_t health);

ENGINE_NODISCARD EngineResult fps_training_target_configure(
    FpsMonster *monster,
    uint32_t persistent_id,
    uint32_t health);

ENGINE_NODISCARD EngineResult fps_training_target_reset(
    FpsMonster *monster);
ENGINE_NODISCARD EngineResult fps_training_target_step(FpsMonster *monster, float delta_time);

#endif
