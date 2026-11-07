#include "game/fps_thermal_pass.h"
#include <math.h>
#include <stdio.h>
#include "core/core_defs.h"
#include "math/scalar_ops.h"

EngineResult fps_thermal_pass_draw_optics(
    FpsUiRenderer *renderer,
    float screen_w,
    float screen_h,
    float blend,
    uint32_t mode)
{
    if (renderer == NULL || screen_w <= FPS_THERMAL_MIN_DIM ||
        screen_h <= FPS_THERMAL_MIN_DIM || blend <= FPS_THERMAL_F32_ZERO || mode >= FPS_BINOCULARS_MODE_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    EngineResult res = ENGINE_RESULT_OK;

    float mask_w = screen_w * FPS_THERMAL_MASK_X_RATIO * blend;
    float mask_h = screen_h * FPS_THERMAL_MASK_Y_RATIO * blend;
    Vec4 mask_col = FPS_THERMAL_COLOR_MASK;
    mask_col.w *= blend;

    res = fps_ui_renderer_add_panel(
        renderer, FPS_THERMAL_F32_ZERO, FPS_THERMAL_F32_ZERO, mask_w, screen_h, mask_col, NULL);
    if (engine_result_is_error(res)) return res;

    res = fps_ui_renderer_add_panel(
        renderer, screen_w - mask_w, FPS_THERMAL_F32_ZERO, mask_w, screen_h, mask_col, NULL);
    if (engine_result_is_error(res)) return res;

    res = fps_ui_renderer_add_panel(
        renderer, mask_w, FPS_THERMAL_F32_ZERO, screen_w - (mask_w * FPS_THERMAL_F32_TWO), mask_h, mask_col, NULL);
    if (engine_result_is_error(res)) return res;

    res = fps_ui_renderer_add_panel(
        renderer, mask_w, screen_h - mask_h, screen_w - (mask_w * FPS_THERMAL_F32_TWO), mask_h, mask_col, NULL);

    return res;
}

EngineResult fps_thermal_pass_draw_reticle(
    FpsUiRenderer *renderer,
    float screen_w,
    float screen_h,
    float blend,
    const FpsThermalTelemetry *telem)
{
    if (renderer == NULL || telem == NULL || screen_w <= FPS_THERMAL_MIN_DIM ||
        screen_h <= FPS_THERMAL_MIN_DIM || blend <= FPS_THERMAL_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    float cx = screen_w * FPS_THERMAL_F32_HALF;
    float cy = screen_h * FPS_THERMAL_F32_HALF;
    Vec4 col = FPS_THERMAL_COLOR_HUD_TEXT;
    col.w *= blend;

    float len = FPS_THERMAL_RETICLE_LEN;
    float gap = FPS_THERMAL_RETICLE_GAP;
    float th = FPS_THERMAL_RETICLE_THICK;
    float hth = th * FPS_THERMAL_F32_HALF;

    EngineResult res = fps_ui_renderer_add_panel(
        renderer, cx - hth, cy - gap - len, th, len, col, NULL);
    if (engine_result_is_error(res)) return res;

    res = fps_ui_renderer_add_panel(
        renderer, cx - hth, cy + gap, th, len, col, NULL);
    if (engine_result_is_error(res)) return res;

    res = fps_ui_renderer_add_panel(
        renderer, cx - gap - len, cy - hth, len, th, col, NULL);
    if (engine_result_is_error(res)) return res;

    res = fps_ui_renderer_add_panel(
        renderer, cx + gap, cy - hth, len, th, col, NULL);
    if (engine_result_is_error(res)) return res;

    if (engine_result_is_error(res)) { return res; }
    if (renderer->font_regular != NULL) {
        float width = screen_w * (FPS_THERMAL_F32_ONE - FPS_THERMAL_MASK_X_RATIO * FPS_THERMAL_F32_TWO);
        UiRect box = {screen_w * FPS_THERMAL_MASK_X_RATIO, screen_h * FPS_THERMAL_CARD_Y_RATIO,
            width, FPS_THERMAL_LABEL_HEIGHT};
        if (renderer->i18n != NULL && telem->mode < FPS_BINOCULARS_MODE_COUNT) {
            static const char *const keys[] = FPS_THERMAL_MODE_KEYS;
            StringView label = string_view_empty();
            res = i18n_get_text_by_key(renderer->i18n, string_view_from_cstr(keys[telem->mode]), &label);
            if (res == ENGINE_RESULT_OK) {
                res = fps_ui_renderer_add_text_box(renderer, box, label, renderer->font_regular,
                    renderer->font_texture_regular, col, UI_TEXT_ALIGN_CENTER, false, NULL);
            }
        }
        if (res != ENGINE_RESULT_OK) { return res; }
        char status[FPS_THERMAL_STATUS_CAPACITY] = {CHAR_NULL_TERMINATOR};
        int length = snprintf(status, sizeof(status), FPS_THERMAL_STATUS_FORMAT, (double)telem->zoom_x, (double)telem->battery_pct);
        if (length < I32_ZERO || (size_t)length >= sizeof(status)) { return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED; }
        box.y = screen_h * FPS_THERMAL_STATUS_Y_RATIO;
        res = fps_ui_renderer_add_text_box(renderer, box, string_view_from_cstr(status), renderer->font_regular,
            renderer->font_texture_regular, col, UI_TEXT_ALIGN_CENTER, false, NULL);
    }
    return res;
}
