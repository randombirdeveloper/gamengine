#include "debug/profiler_overlay.h"
#include <string.h>
#include "config/config_number.h"

ENGINE_NODISCARD EngineResult profiler_overlay_init(
    ProfilerOverlay *overlay,
    Allocator *allocator,
    TelemetryTracker *tracker,
    I18nContext *i18n,
    const AssetFontAtlas *font)
{
    if (overlay == NULL || allocator == NULL || tracker == NULL || i18n == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(overlay, (int)TELEMETRY_U32_ZERO, sizeof(ProfilerOverlay));
    overlay->allocator = allocator;
    overlay->tracker = tracker;
    overlay->i18n = i18n;
    overlay->font = font;
    overlay->visible = true;

    EngineResult res = ui_widget_tree_init(&overlay->widget_tree, allocator, i18n);
    if (res != ENGINE_RESULT_OK) return res;

    if (i18n != NULL) {
        res = i18n_intern_key(i18n, string_view_from_cstr(DEBUG_LOCALE_KEY_TITLE), &overlay->key_title);
        if (res != ENGINE_RESULT_OK) return res;
        res = i18n_intern_key(i18n, string_view_from_cstr(DEBUG_LOCALE_KEY_FRAME_TIME), &overlay->key_frame_time);
        if (res != ENGINE_RESULT_OK) return res;
        res = i18n_intern_key(i18n, string_view_from_cstr(DEBUG_LOCALE_KEY_DRAW_CALLS), &overlay->key_draw_calls);
        if (res != ENGINE_RESULT_OK) return res;
        res = i18n_intern_key(i18n, string_view_from_cstr(DEBUG_LOCALE_KEY_ARENA_USAGE), &overlay->key_arena_usage);
        if (res != ENGINE_RESULT_OK) return res;
    }

    UiTransform panel_tf = {
        .anchor_min = vec2_create(UI_FLOAT_ZERO, UI_FLOAT_ONE),
        .anchor_max = vec2_create(UI_FLOAT_ZERO, UI_FLOAT_ONE),
        .pivot = vec2_create(UI_FLOAT_ZERO, UI_FLOAT_ONE),
        .rect = {
            .x = PROFILER_OVERLAY_MARGIN,
            .y = -PROFILER_OVERLAY_MARGIN - PROFILER_OVERLAY_PANEL_H,
            .width = PROFILER_OVERLAY_PANEL_W,
            .height = PROFILER_OVERLAY_PANEL_H
        },
        .layout_dir = UI_LAYOUT_DIR_VERTICAL,
        .spacing = UI_FLOAT_ZERO
    };

    Vec4 bg_col = vec4_create(
        PROFILER_OVERLAY_BG_COLOR_R,
        PROFILER_OVERLAY_BG_COLOR_G,
        PROFILER_OVERLAY_BG_COLOR_B,
        PROFILER_OVERLAY_BG_COLOR_A);

    res = ui_widget_tree_create_panel(&overlay->widget_tree, UI_WIDGET_INVALID_INDEX, &panel_tf, bg_col, &overlay->panel_widget_idx);
    if (res != ENGINE_RESULT_OK) return res;

    Vec4 text_col = vec4_create(
        PROFILER_OVERLAY_TEXT_COLOR_R,
        PROFILER_OVERLAY_TEXT_COLOR_G,
        PROFILER_OVERLAY_TEXT_COLOR_B,
        PROFILER_OVERLAY_TEXT_COLOR_A);

    UiTransform title_tf = {
        .anchor_min = vec2_create(UI_FLOAT_ZERO, UI_FLOAT_ONE),
        .anchor_max = vec2_create(UI_FLOAT_ONE, UI_FLOAT_ONE),
        .pivot = vec2_create(UI_FLOAT_ZERO, UI_FLOAT_ONE),
        .rect = { .x = UI_FLOAT_ZERO, .y = -PROFILER_OVERLAY_START_Y, .width = PROFILER_OVERLAY_PANEL_W, .height = PROFILER_OVERLAY_ROW_H }
    };
    res = ui_widget_tree_create_text(&overlay->widget_tree, overlay->panel_widget_idx, &title_tf, overlay->key_title, font, text_col, UI_TEXT_ALIGN_LEFT, &overlay->title_widget_idx);
    if (res != ENGINE_RESULT_OK) return res;

    UiTransform ft_tf = {
        .anchor_min = vec2_create(UI_FLOAT_ZERO, UI_FLOAT_ONE),
        .anchor_max = vec2_create(UI_FLOAT_ONE, UI_FLOAT_ONE),
        .pivot = vec2_create(UI_FLOAT_ZERO, UI_FLOAT_ONE),
        .rect = { .x = UI_FLOAT_ZERO, .y = -PROFILER_OVERLAY_START_Y - PROFILER_OVERLAY_STEP_Y, .width = PROFILER_OVERLAY_PANEL_W, .height = PROFILER_OVERLAY_ROW_H }
    };
    res = ui_widget_tree_create_text(&overlay->widget_tree, overlay->panel_widget_idx, &ft_tf, overlay->key_frame_time, font, text_col, UI_TEXT_ALIGN_LEFT, &overlay->frame_time_widget_idx);
    if (res != ENGINE_RESULT_OK) return res;

    UiTransform dc_tf = {
        .anchor_min = vec2_create(UI_FLOAT_ZERO, UI_FLOAT_ONE),
        .anchor_max = vec2_create(UI_FLOAT_ONE, UI_FLOAT_ONE),
        .pivot = vec2_create(UI_FLOAT_ZERO, UI_FLOAT_ONE),
        .rect = { .x = UI_FLOAT_ZERO, .y = -PROFILER_OVERLAY_START_Y - (PROFILER_OVERLAY_STEP_Y * UI_FLOAT_TWO), .width = PROFILER_OVERLAY_PANEL_W, .height = PROFILER_OVERLAY_ROW_H }
    };
    res = ui_widget_tree_create_text(&overlay->widget_tree, overlay->panel_widget_idx, &dc_tf, overlay->key_draw_calls, font, text_col, UI_TEXT_ALIGN_LEFT, &overlay->draw_calls_widget_idx);
    if (res != ENGINE_RESULT_OK) return res;

    UiTransform ar_tf = {
        .anchor_min = vec2_create(UI_FLOAT_ZERO, UI_FLOAT_ONE),
        .anchor_max = vec2_create(UI_FLOAT_ONE, UI_FLOAT_ONE),
        .pivot = vec2_create(UI_FLOAT_ZERO, UI_FLOAT_ONE),
        .rect = { .x = UI_FLOAT_ZERO, .y = -PROFILER_OVERLAY_START_Y - (PROFILER_OVERLAY_STEP_Y * PROFILER_OVERLAY_ROW_3), .width = PROFILER_OVERLAY_PANEL_W, .height = PROFILER_OVERLAY_ROW_H }
    };
    res = ui_widget_tree_create_text(&overlay->widget_tree, overlay->panel_widget_idx, &ar_tf, overlay->key_arena_usage, font, text_col, UI_TEXT_ALIGN_LEFT, &overlay->arena_widget_idx);
    return res;
}

ENGINE_NODISCARD EngineResult profiler_overlay_cleanup(
    ProfilerOverlay *overlay)
{
    if (overlay == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    return ui_widget_tree_cleanup(&overlay->widget_tree);
}

void profiler_overlay_toggle(ProfilerOverlay *overlay)
{
    if (overlay != NULL) {
        overlay->visible = !overlay->visible;
    }
}

void profiler_overlay_set_visible(ProfilerOverlay *overlay, bool visible)
{
    if (overlay != NULL) {
        overlay->visible = visible;
    }
}

ENGINE_NODISCARD bool profiler_overlay_is_visible(const ProfilerOverlay *overlay)
{
    return (overlay != NULL) && overlay->visible;
}

ENGINE_NODISCARD EngineResult profiler_overlay_update(
    ProfilerOverlay *overlay,
    float canvas_width,
    float canvas_height)
{
    if (overlay == NULL || canvas_width <= UI_FLOAT_ZERO || canvas_height <= UI_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!overlay->visible) return ENGINE_RESULT_OK;

    FrameTelemetrySample sample;
    EngineResult res = telemetry_tracker_get_latest(overlay->tracker, &sample);
    if (res == ENGINE_RESULT_OK) {
        char buf_frame[I18N_FMT_INT64_BUF_BYTES];
        size_t len_frame = (size_t)TELEMETRY_U32_ZERO;
        engine_result_ignore(config_format_int64((int64_t)sample.total_frame_ms, buf_frame, sizeof(buf_frame), &len_frame));
        I18nFormatParam p_frame = { string_view_from_cstr(DEBUG_PARAM_FRAME_MS), string_view_from_parts(buf_frame, len_frame) };
        engine_result_ignore(ui_widget_tree_set_text_params(&overlay->widget_tree, overlay->frame_time_widget_idx, &p_frame, UI_U32_ONE));

        char buf_dc[I18N_FMT_INT64_BUF_BYTES];
        size_t len_dc = (size_t)TELEMETRY_U32_ZERO;
        engine_result_ignore(config_format_int64((int64_t)sample.draw_calls, buf_dc, sizeof(buf_dc), &len_dc));
        I18nFormatParam p_dc = { string_view_from_cstr(DEBUG_PARAM_DRAW_CALLS), string_view_from_parts(buf_dc, len_dc) };
        engine_result_ignore(ui_widget_tree_set_text_params(&overlay->widget_tree, overlay->draw_calls_widget_idx, &p_dc, UI_U32_ONE));

        char buf_used[I18N_FMT_INT64_BUF_BYTES];
        size_t len_used = (size_t)TELEMETRY_U32_ZERO;
        engine_result_ignore(config_format_int64((int64_t)(sample.frame_arena_bytes / PROFILER_OVERLAY_BYTES_PER_KB), buf_used, sizeof(buf_used), &len_used));

        char buf_cap[I18N_FMT_INT64_BUF_BYTES];
        size_t len_cap = (size_t)TELEMETRY_U32_ZERO;
        engine_result_ignore(config_format_int64((int64_t)(overlay->tracker->budget.max_arena_bytes / PROFILER_OVERLAY_BYTES_PER_KB), buf_cap, sizeof(buf_cap), &len_cap));

        I18nFormatParam p_arena[UI_U32_TWO] = {
            { string_view_from_cstr(DEBUG_PARAM_USED_KB), string_view_from_parts(buf_used, len_used) },
            { string_view_from_cstr(DEBUG_PARAM_CAP_KB), string_view_from_parts(buf_cap, len_cap) }
        };
        engine_result_ignore(ui_widget_tree_set_text_params(&overlay->widget_tree, overlay->arena_widget_idx, p_arena, UI_U32_TWO));
    }

    return ui_widget_tree_update_layout(&overlay->widget_tree, canvas_width, canvas_height);
}

ENGINE_NODISCARD EngineResult profiler_overlay_get_widget_tree(
    const ProfilerOverlay *overlay,
    const UiWidgetTree **out_tree)
{
    if (overlay == NULL || out_tree == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    *out_tree = &overlay->widget_tree;
    return ENGINE_RESULT_OK;
}
