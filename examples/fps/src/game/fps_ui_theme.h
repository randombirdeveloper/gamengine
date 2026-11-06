#ifndef GAME_FPS_UI_THEME_H
#define GAME_FPS_UI_THEME_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_ui_theme_defs.h"
#include "game/fps_ui_palette.h"
#include "memory/allocator.h"
#include "vfs/vfs_context.h"

typedef struct FpsUiTheme {
    FpsUiPalette palette;
    float font_size_primary;
    float font_size_title;
    float font_size_body;
    float font_size_caption;
    float line_height_factor;
    float text_scale;
    float margin_compact;
    float margin_hd;
    float margin_fhd;
    float margin_qhd;
    float widget_padding;
    float gap_spacing;
    float compact_max_h;
    float hd_max_h;
    float fhd_max_h;
} FpsUiTheme;

ENGINE_NODISCARD EngineResult fps_ui_theme_default(
    FpsUiTheme *out_theme);

ENGINE_NODISCARD EngineResult fps_ui_theme_load(
    VfsContext *vfs,
    Allocator *allocator,
    FpsUiTheme *out_theme);

uint32_t fps_ui_theme_resolve_profile(
    const FpsUiTheme *theme,
    float screen_h);

float fps_ui_theme_get_margin(
    const FpsUiTheme *theme,
    uint32_t profile);

float fps_ui_theme_get_scale(
    const FpsUiTheme *theme,
    uint32_t profile);

#endif
