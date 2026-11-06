#ifndef GAME_FPS_UI_MINIMAP_H
#define GAME_FPS_UI_MINIMAP_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_ui_hud_widgets.h"

ENGINE_NODISCARD EngineResult fps_ui_minimap_build(
    const FpsUiHudWidgetsContext *ctx);

#endif
