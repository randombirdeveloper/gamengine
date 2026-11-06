#ifndef GAME_FPS_UI_SHOP_VIEW_H
#define GAME_FPS_UI_SHOP_VIEW_H
#include "game/fps_ui_menu.h"
ENGINE_NODISCARD EngineResult fps_ui_shop_view_layout(FpsUiMenu *menu, float width, float height);
ENGINE_NODISCARD EngineResult fps_ui_shop_view_build(const FpsUiMenu *menu, UiWidgetTree *tree, const FpsUiMenuDrawContext *context);
ENGINE_NODISCARD EngineResult fps_ui_shop_view_navigate(FpsUiMenu *menu, bool right);
#endif
