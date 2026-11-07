#include "game/fps_scope_reticle.h"
#include <math.h>
#include "core/core_defs.h"

static EngineResult draw_hash_ticks(
    FpsUiRenderer *renderer,
    float cx,
    float cy,
    Vec4 tick_col)
{
    static const float offsets[FPS_SCOPE_RETICLE_TICK_COUNT] = {
        FPS_SCOPE_RETICLE_TICK_OFFSET_1,
        FPS_SCOPE_RETICLE_TICK_OFFSET_2,
        FPS_SCOPE_RETICLE_TICK_OFFSET_3
    };
    for (size_t i = INDEX_FIRST; i < FPS_SCOPE_RETICLE_TICK_COUNT; ++i) {
        float off = offsets[i];
        EngineResult res = fps_ui_renderer_add_panel(
            renderer, cx - FPS_SCOPE_RETICLE_TICK_HALF, cy + off,
            FPS_SCOPE_RETICLE_TICK_LEN, FPS_SCOPE_RETICLE_HAIR_THICK, tick_col, NULL);
        if (engine_result_is_error(res)) return res;

        res = fps_ui_renderer_add_panel(
            renderer, cx - FPS_SCOPE_RETICLE_TICK_HALF, cy - off,
            FPS_SCOPE_RETICLE_TICK_LEN, FPS_SCOPE_RETICLE_HAIR_THICK, tick_col, NULL);
        if (engine_result_is_error(res)) return res;

        res = fps_ui_renderer_add_panel(
            renderer, cx + off, cy - FPS_SCOPE_RETICLE_TICK_HALF,
            FPS_SCOPE_RETICLE_HAIR_THICK, FPS_SCOPE_RETICLE_TICK_LEN, tick_col, NULL);
        if (engine_result_is_error(res)) return res;

        res = fps_ui_renderer_add_panel(
            renderer, cx - off, cy - FPS_SCOPE_RETICLE_TICK_HALF,
            FPS_SCOPE_RETICLE_HAIR_THICK, FPS_SCOPE_RETICLE_TICK_LEN, tick_col, NULL);
        if (engine_result_is_error(res)) return res;
    }
    return ENGINE_RESULT_OK;
}

static EngineResult draw_hairlines(
    FpsUiRenderer *renderer,
    float cx,
    float cy,
    float radius,
    Vec4 hair_col)
{
    float h_thick = FPS_SCOPE_RETICLE_HAIR_THICK;
    float half_thick = h_thick * FPS_SCOPE_RETICLE_F32_HALF;
    float gap = FPS_SCOPE_RETICLE_CENTER_GAP;
    float span = radius - gap;

    EngineResult res = fps_ui_renderer_add_panel(
        renderer, cx - radius, cy - half_thick, span, h_thick, hair_col, NULL);
    if (engine_result_is_error(res)) return res;

    res = fps_ui_renderer_add_panel(
        renderer, cx + gap, cy - half_thick, span, h_thick, hair_col, NULL);
    if (engine_result_is_error(res)) return res;

    res = fps_ui_renderer_add_panel(
        renderer, cx - half_thick, cy - radius, h_thick, span, hair_col, NULL);
    if (engine_result_is_error(res)) return res;

    res = fps_ui_renderer_add_panel(
        renderer, cx - half_thick, cy + gap, h_thick, span, hair_col, NULL);
    return res;
}

static EngineResult draw_heavy_posts(
    FpsUiRenderer *renderer,
    float cx,
    float cy,
    float radius,
    Vec4 post_col)
{
    float p_thick = FPS_SCOPE_RETICLE_POST_THICK;
    float p_half = p_thick * FPS_SCOPE_RETICLE_F32_HALF;
    float post_len = radius * FPS_SCOPE_RETICLE_POST_RATIO;

    EngineResult res = fps_ui_renderer_add_panel(
        renderer, cx - radius, cy - p_half, post_len, p_thick, post_col, NULL);
    if (engine_result_is_error(res)) return res;

    res = fps_ui_renderer_add_panel(
        renderer, cx + radius - post_len, cy - p_half, post_len, p_thick, post_col, NULL);
    if (engine_result_is_error(res)) return res;

    res = fps_ui_renderer_add_panel(
        renderer, cx - p_half, cy + radius - post_len, p_thick, post_len, post_col, NULL);
    if (engine_result_is_error(res)) return res;

    res = fps_ui_renderer_add_panel(
        renderer, cx - p_half, cy - radius, p_thick, post_len, post_col, NULL);
    return res;
}

EngineResult fps_scope_reticle_draw(
    FpsUiRenderer *renderer,
    const FpsScopeReticleDesc *desc)
{
    if (renderer == NULL || desc == NULL ||
        desc->lens_rect.width <= FPS_SCOPE_RETICLE_F32_ZERO ||
        desc->lens_rect.height <= FPS_SCOPE_RETICLE_F32_ZERO ||
        desc->alpha <= FPS_SCOPE_RETICLE_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    float cx = desc->lens_rect.x + (desc->lens_rect.width * FPS_SCOPE_RETICLE_F32_HALF);
    float cy = desc->lens_rect.y + (desc->lens_rect.height * FPS_SCOPE_RETICLE_F32_HALF);
    float radius = desc->lens_rect.width * FPS_SCOPE_RETICLE_F32_HALF;

    Vec4 hair_col = FPS_SCOPE_RETICLE_COLOR_HAIR;
    hair_col.w *= desc->alpha;
    Vec4 post_col = FPS_SCOPE_RETICLE_COLOR_POST;
    post_col.w *= desc->alpha;
    Vec4 dot_col = desc->illuminated ? FPS_SCOPE_RETICLE_COLOR_DOT : FPS_SCOPE_RETICLE_COLOR_HAIR;
    dot_col.w *= desc->alpha;
    Vec4 tick_col = FPS_SCOPE_RETICLE_COLOR_TICK;
    tick_col.w *= desc->alpha;

    EngineResult res = draw_heavy_posts(renderer, cx, cy, radius, post_col);
    if (engine_result_is_error(res)) return res;

    res = draw_hairlines(renderer, cx, cy, radius, hair_col);
    if (engine_result_is_error(res)) return res;

    res = draw_hash_ticks(renderer, cx, cy, tick_col);
    if (engine_result_is_error(res)) return res;

    res = fps_ui_renderer_add_panel(
        renderer,
        cx - FPS_SCOPE_RETICLE_DOT_HALF,
        cy - FPS_SCOPE_RETICLE_DOT_HALF,
        FPS_SCOPE_RETICLE_DOT_DIM,
        FPS_SCOPE_RETICLE_DOT_DIM,
        dot_col, NULL);

    return res;
}
