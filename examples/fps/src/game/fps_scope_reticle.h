#ifndef GAME_FPS_SCOPE_RETICLE_H
#define GAME_FPS_SCOPE_RETICLE_H

#include "core/engine_result.h"
#include "game/fps_scope_reticle_defs.h"
#include "game/fps_ui_renderer.h"

ENGINE_NODISCARD EngineResult fps_scope_reticle_draw(
    FpsUiRenderer *renderer,
    const FpsScopeReticleDesc *desc);

#endif
