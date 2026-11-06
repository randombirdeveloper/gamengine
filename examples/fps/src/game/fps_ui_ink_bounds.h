#ifndef GAME_FPS_UI_INK_BOUNDS_H
#define GAME_FPS_UI_INK_BOUNDS_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_ui_renderer.h"

ENGINE_NODISCARD EngineResult fps_ui_ink_bounds_validate(
    const FpsUiRenderer *renderer);

#endif
