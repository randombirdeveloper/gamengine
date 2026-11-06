#ifndef GAME_FPS_UI_CARDS_H
#define GAME_FPS_UI_CARDS_H

#include "assets/loader_font_atlas.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "game/fps_ui_cards_defs.h"
#include "game/fps_ui_hud_widgets.h"
#include "ui/ui_layout.h"

typedef struct FpsUiRenderer FpsUiRenderer;

ENGINE_NODISCARD EngineResult fps_ui_cards_draw_icon(
    FpsUiRenderer *r,
    FpsUiIconType icon,
    float x,
    float y,
    float size,
    Vec4 color);

ENGINE_NODISCARD EngineResult fps_ui_cards_draw_frame(
    FpsUiRenderer *r,
    UiRect rect,
    Vec4 bg_col,
    Vec4 border_col,
    Vec4 accent_col,
    float border_w,
    float accent_w);

ENGINE_NODISCARD EngineResult fps_ui_cards_draw_stat(
    FpsUiRenderer *r,
    UiRect rect,
    FpsUiIconType icon,
    StringView title,
    StringView value,
    Vec4 accent_col,
    const AssetFontAtlas *font,
    RhiTextureHandle font_tex);

ENGINE_NODISCARD EngineResult fps_ui_cards_build_header(
    const FpsUiHudWidgetsContext *ctx);

#endif
