#ifndef GAME_FPS_UI_LOADOUT_H
#define GAME_FPS_UI_LOADOUT_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_ui_hud_widgets.h"

ENGINE_NODISCARD EngineResult fps_ui_loadout_build(
    const FpsUiHudWidgetsContext *ctx);

#endif
