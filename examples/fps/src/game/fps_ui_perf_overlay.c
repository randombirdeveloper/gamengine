#include "game/fps_ui_perf_overlay.h"
#include <stdio.h>
#include <string.h>
#include "core/core_defs.h"

EngineResult fps_ui_perf_overlay_init(FpsUiPerfOverlay *overlay)
{
    if (overlay == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(overlay, (int)U32_ZERO, sizeof(*overlay));
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_perf_overlay_update(FpsUiPerfOverlay *overlay, float dt_seconds)
{
    if (overlay == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float dt = dt_seconds > FPS_PERF_OVERLAY_MIN_DT ? dt_seconds : FPS_PERF_OVERLAY_MIN_DT;
    overlay->accumulated_time += dt;
    overlay->frame_count += U32_ONE;
    overlay->timer += dt;
    if (overlay->timer >= FPS_PERF_OVERLAY_UPDATE_INTERVAL) {
        float avg_dt = overlay->accumulated_time / (float)overlay->frame_count;
        overlay->fps = avg_dt > FLOAT_ZERO ? (FLOAT_ONE / avg_dt) : FLOAT_ZERO;
        overlay->frame_time_ms = avg_dt * FPS_PERF_OVERLAY_MS_MULT;
        snprintf(
            overlay->text_buffer,
            sizeof(overlay->text_buffer),
            FPS_PERF_OVERLAY_FMT,
            (double)overlay->fps,
            (double)overlay->frame_time_ms);
        overlay->timer = FLOAT_ZERO;
        overlay->accumulated_time = FLOAT_ZERO;
        overlay->frame_count = U32_ZERO;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_perf_overlay_build_widgets(
    const FpsUiPerfOverlay *overlay,
    UiWidgetTree *tree,
    const AssetFontAtlas *font,
    RhiTextureHandle font_texture,
    RhiTextureHandle white_texture,
    float text_scale,
    float canvas_width)
{
    if (overlay == NULL || tree == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (overlay->text_buffer[INDEX_FIRST] == CHAR_NULL_TERMINATOR) {
        return ENGINE_RESULT_OK;
    }
    float scale = text_scale > FLOAT_ZERO ? text_scale : FLOAT_ONE;
    float box_w = FPS_PERF_OVERLAY_BOX_W * scale;
    float box_h = FPS_PERF_OVERLAY_BOX_H * scale;
    float box_x = canvas_width - box_w - (FPS_PERF_OVERLAY_PAD_X * scale);
    float box_y = FPS_PERF_OVERLAY_PAD_Y * scale;

    UiTransform bg_tf = { .rect = { box_x, box_y, box_w, box_h } };
    uint32_t bg_idx = UI_WIDGET_INVALID_INDEX;
    EngineResult res = ui_widget_tree_create_panel(tree, UI_WIDGET_INVALID_INDEX, &bg_tf, FPS_PERF_OVERLAY_BG_COLOR, &bg_idx);
    if (engine_result_is_error(res)) {
        return res;
    }
    if (bg_idx != UI_WIDGET_INVALID_INDEX) {
        tree->widgets[bg_idx].texture = white_texture;
    }

    if (font != NULL) {
        UiTransform text_tf = { .rect = { box_x, box_y, box_w, box_h } };
        uint32_t text_idx = UI_WIDGET_INVALID_INDEX;
        res = ui_widget_tree_create_text_direct(
            tree,
            UI_WIDGET_INVALID_INDEX,
            &text_tf,
            string_view_from_cstr(overlay->text_buffer),
            font,
            font_texture,
            FPS_PERF_OVERLAY_TEXT_COLOR,
            UI_TEXT_ALIGN_CENTER,
            &text_idx);
        if (engine_result_is_ok(res) && text_idx != UI_WIDGET_INVALID_INDEX) {
            float fsc = scale * (FPS_PERF_OVERLAY_FONT_SIZE / font->font_size);
            engine_result_ignore(ui_widget_tree_set_text_scale(tree, text_idx, fsc));
        }
    }
    return ENGINE_RESULT_OK;
}
