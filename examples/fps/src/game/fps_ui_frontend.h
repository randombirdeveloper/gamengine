#ifndef GAME_FPS_UI_FRONTEND_H
#define GAME_FPS_UI_FRONTEND_H
#include "game/fps_ui_menu_draw.h"
ENGINE_NODISCARD EngineResult fps_ui_frontend_layout(FpsUiMenu *menu, float width, float height);
ENGINE_NODISCARD EngineResult fps_ui_frontend_build(const FpsUiMenu *menu, UiWidgetTree *tree, const FpsUiMenuDrawContext *context);
#endif
