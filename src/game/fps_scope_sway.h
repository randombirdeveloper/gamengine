#ifndef GAME_FPS_SCOPE_SWAY_H
#define GAME_FPS_SCOPE_SWAY_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_scope_sway_defs.h"

ENGINE_NODISCARD EngineResult fps_scope_sway_init(FpsScopeSwayState *state);

ENGINE_NODISCARD EngineResult fps_scope_sway_reset(FpsScopeSwayState *state);

ENGINE_NODISCARD EngineResult fps_scope_sway_update(
    FpsScopeSwayState *state,
    const FpsScopeSwayInput *input,
    FpsScopeSwayOutput *out_output);

#endif
