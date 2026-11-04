#ifndef GAME_FPS_UI_HUD_WIDGETS_H
#define GAME_FPS_UI_HUD_WIDGETS_H

#include "assets/loader_font_atlas.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_hud_model.h"
#include "game/fps_hud_texts.h"
#include "game/fps_render_snapshot.h"
#include "game/fps_ui_hud_widgets_defs.h"
#include "game/fps_ui_renderer_defs.h"
#include "ui/ui_widget_tree.h"

typedef struct FpsUiRenderer FpsUiRenderer;

typedef struct FpsUiHudWidgetsContext {
    FpsUiRenderer *renderer;
    const FpsRenderSnapshot *snapshot;
    const FpsHudModel *hud_model;
    const FpsHudTexts *texts;
    float delta_time;
} FpsUiHudWidgetsContext;

ENGINE_NODISCARD EngineResult fps_ui_hud_widgets_build_crosshair(
    const FpsUiHudWidgetsContext *ctx);

ENGINE_NODISCARD EngineResult fps_ui_hud_widgets_build_player(
    const FpsUiHudWidgetsContext *ctx);

ENGINE_NODISCARD EngineResult fps_ui_hud_widgets_build_weapon(
    const FpsUiHudWidgetsContext *ctx);

ENGINE_NODISCARD EngineResult fps_ui_hud_widgets_build_tooltip(
    const FpsUiHudWidgetsContext *ctx);

ENGINE_NODISCARD EngineResult fps_ui_hud_widgets_build_enemy_bars(
    const FpsUiHudWidgetsContext *ctx);

ENGINE_NODISCARD EngineResult fps_ui_hud_widgets_build_header(
    const FpsUiHudWidgetsContext *ctx);

#endif
