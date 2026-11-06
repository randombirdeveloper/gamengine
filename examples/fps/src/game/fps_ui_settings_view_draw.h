#ifndef GAME_FPS_UI_SETTINGS_VIEW_DRAW_H
#define GAME_FPS_UI_SETTINGS_VIEW_DRAW_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_ui_menu.h"
#include "game/fps_ui_settings_view.h"
#include "ui/ui_widget_tree.h"

ENGINE_NODISCARD EngineResult fps_ui_settings_view_draw_build_widgets(
    const FpsUiSettingsView *view,
    UiWidgetTree *tree,
    const FpsUiMenuDrawContext *ctx);

#endif
