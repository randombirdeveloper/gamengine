#ifndef DEBUG_PROFILER_OVERLAY_H
#define DEBUG_PROFILER_OVERLAY_H

#include <stdbool.h>
#include "assets/asset_defs.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "debug/debug_defs.h"
#include "debug/telemetry_tracker.h"
#include "i18n/i18n_context.h"
#include "memory/allocator.h"
#include "ui/ui_widget_tree.h"

typedef struct ProfilerOverlay {
    Allocator *allocator;
    TelemetryTracker *tracker;
    I18nContext *i18n;
    const AssetFontAtlas *font;
    UiWidgetTree widget_tree;
    bool visible;
    uint32_t panel_widget_idx;
    uint32_t title_widget_idx;
    uint32_t frame_time_widget_idx;
    uint32_t draw_calls_widget_idx;
    uint32_t arena_widget_idx;
    StringId key_title;
    StringId key_frame_time;
    StringId key_draw_calls;
    StringId key_arena_usage;
} ProfilerOverlay;

ENGINE_NODISCARD EngineResult profiler_overlay_init(
    ProfilerOverlay *overlay,
    Allocator *allocator,
    TelemetryTracker *tracker,
    I18nContext *i18n,
    const AssetFontAtlas *font);

ENGINE_NODISCARD EngineResult profiler_overlay_cleanup(
    ProfilerOverlay *overlay);

void profiler_overlay_toggle(
    ProfilerOverlay *overlay);

void profiler_overlay_set_visible(
    ProfilerOverlay *overlay,
    bool visible);

ENGINE_NODISCARD bool profiler_overlay_is_visible(
    const ProfilerOverlay *overlay);

ENGINE_NODISCARD EngineResult profiler_overlay_update(
    ProfilerOverlay *overlay,
    float canvas_width,
    float canvas_height);

ENGINE_NODISCARD EngineResult profiler_overlay_get_widget_tree(
    const ProfilerOverlay *overlay,
    const UiWidgetTree **out_tree);

#endif
