#ifndef GAME_FPS_BINOCULARS_H
#define GAME_FPS_BINOCULARS_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_binoculars_defs.h"
#include "game/fps_game_input_types.h"

ENGINE_NODISCARD EngineResult fps_binoculars_step(
    FpsBinoculars *binoculars, FpsGameInput *input, bool blocked, float delta_time);

ENGINE_NODISCARD EngineResult fps_binoculars_init(
    FpsBinoculars *b);

ENGINE_NODISCARD EngineResult fps_binoculars_toggle(
    FpsBinoculars *b);

ENGINE_NODISCARD EngineResult fps_binoculars_cycle_mode(
    FpsBinoculars *b);

ENGINE_NODISCARD EngineResult fps_binoculars_cycle_zoom(
    FpsBinoculars *b);

ENGINE_NODISCARD EngineResult fps_binoculars_update(
    FpsBinoculars *b,
    float delta_time);

bool fps_binoculars_is_active(
    const FpsBinoculars *b);

float fps_binoculars_get_zoom(
    const FpsBinoculars *b);

uint32_t fps_binoculars_get_mode(
    const FpsBinoculars *b);

#endif
