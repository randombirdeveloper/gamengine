#include "game/fps_thermal_pass.h"
#include <math.h>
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
        screen_h <= FPS_THERMAL_MIN_DIM || blend <= FPS_THERMAL_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    Vec4 tint_col = (mode == FPS_BINOCULARS_MODE_WHITE_HOT) ?
        FPS_THERMAL_COLOR_BG_WHITE_HOT : FPS_THERMAL_COLOR_BG_BLACK_HOT;
    tint_col.w *= math_clamp_f32(blend, FPS_THERMAL_F32_ZERO, FPS_THERMAL_F32_ONE) * FPS_THERMAL_OPACITY_MULT;

    EngineResult res = fps_ui_renderer_add_panel(
        renderer, FPS_THERMAL_F32_ZERO, FPS_THERMAL_F32_ZERO, screen_w, screen_h, tint_col, NULL);
    if (engine_result_is_error(res)) return res;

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

    float card_w = FPS_THERMAL_CARD_W;
    float card_h = FPS_THERMAL_CARD_H;
    res = fps_ui_renderer_add_panel(
        renderer, cx - (card_w * FPS_THERMAL_F32_HALF), screen_h * FPS_THERMAL_CARD_Y_RATIO, card_w, card_h, col, NULL);

    return res;
}

EngineResult fps_thermal_pass_draw_heat_target(
    FpsUiRenderer *renderer,
    Vec2 screen_pos,
    float width,
    float height,
    uint32_t mode,
    float intensity)
{
    if (renderer == NULL || width <= FPS_THERMAL_F32_ZERO ||
        height <= FPS_THERMAL_F32_ZERO || intensity <= FPS_THERMAL_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    Vec4 hcol = (mode == FPS_BINOCULARS_MODE_WHITE_HOT) ?
        FPS_THERMAL_COLOR_HEAT_WHITE : FPS_THERMAL_COLOR_HEAT_BLACK;
    hcol.w *= math_clamp_f32(intensity, FPS_THERMAL_F32_ZERO, FPS_THERMAL_F32_ONE);

    float hw = width * FPS_THERMAL_F32_HALF;
    float hh = height * FPS_THERMAL_F32_HALF;
    return fps_ui_renderer_add_panel(
        renderer, screen_pos.x - hw, screen_pos.y - hh, width, height, hcol, NULL);
}
