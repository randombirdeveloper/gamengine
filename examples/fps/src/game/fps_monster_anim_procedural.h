#ifndef GAME_FPS_MONSTER_ANIM_PROCEDURAL_H
#define GAME_FPS_MONSTER_ANIM_PROCEDURAL_H

#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "math/mat4.h"

ENGINE_NODISCARD EngineResult fps_monster_anim_procedural_compute(
    uint32_t monster_kind,
    uint32_t anim_state,
    float anim_time,
    float duration,
    Mat4 *out_posture);

#endif
