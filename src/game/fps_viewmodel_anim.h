#ifndef GAME_FPS_VIEWMODEL_ANIM_H
#define GAME_FPS_VIEWMODEL_ANIM_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_viewmodel_anim_defs.h"
#include "math/quat.h"
#include "math/vec3.h"

typedef struct FpsViewmodelAnimState {
    uint32_t state;
    uint32_t weapon_type;
    float anim_time;
    float duration;
    bool is_playing;
} FpsViewmodelAnimState;

ENGINE_NODISCARD EngineResult fps_viewmodel_anim_init(
    FpsViewmodelAnimState *anim);

ENGINE_NODISCARD EngineResult fps_viewmodel_anim_play(
    FpsViewmodelAnimState *anim,
    uint32_t state,
    uint32_t weapon_type,
    float duration);

ENGINE_NODISCARD EngineResult fps_viewmodel_anim_cancel(
    FpsViewmodelAnimState *anim);

ENGINE_NODISCARD EngineResult fps_viewmodel_anim_update(
    FpsViewmodelAnimState *anim,
    float delta_time);

ENGINE_NODISCARD EngineResult fps_viewmodel_anim_get_transform(
    const FpsViewmodelAnimState *anim,
    Vec3 *out_offset,
    Quat *out_rotation);

#endif
