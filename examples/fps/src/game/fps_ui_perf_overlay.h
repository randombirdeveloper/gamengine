#ifndef GAME_FPS_UI_PERF_OVERLAY_H
#define GAME_FPS_UI_PERF_OVERLAY_H

#include "assets/loader_font_atlas.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_ui_perf_overlay_defs.h"
#include "renderer/rhi/rhi_types.h"
#include "ui/ui_widget_tree.h"

typedef struct FpsUiPerfOverlay {
    float fps;
    float frame_time_ms;
    float timer;
    float accumulated_time;
    uint32_t frame_count;
    char text_buffer[FPS_PERF_OVERLAY_TEXT_CAP];
} FpsUiPerfOverlay;

ENGINE_NODISCARD EngineResult fps_ui_perf_overlay_init(
    FpsUiPerfOverlay *overlay);

ENGINE_NODISCARD EngineResult fps_ui_perf_overlay_update(
    FpsUiPerfOverlay *overlay,
    float dt_seconds);

ENGINE_NODISCARD EngineResult fps_ui_perf_overlay_build_widgets(
    const FpsUiPerfOverlay *overlay,
    UiWidgetTree *tree,
    const AssetFontAtlas *font,
    RhiTextureHandle font_texture,
    RhiTextureHandle white_texture,
    float text_scale,
    float canvas_width);

#endif
