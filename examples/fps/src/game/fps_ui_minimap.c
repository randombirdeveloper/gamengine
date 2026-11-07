#include "game/fps_ui_minimap.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_minimap.h"
#include "game/fps_minimap_floorplan.h"
#include "game/fps_ui_minimap_defs.h"
#include "game/fps_ui_renderer.h"

static EngineResult draw_rect_outline(
    FpsUiRenderer *r, UiRect rect, float thickness, Vec4 color)
{
    EngineResult res = fps_ui_renderer_add_panel(r, rect.x, rect.y, rect.width, thickness, color, NULL);
    if (engine_result_is_ok(res)) {
        res = fps_ui_renderer_add_panel(r, rect.x, rect.y + rect.height - thickness, rect.width, thickness, color, NULL);
    }
    if (engine_result_is_ok(res)) {
        res = fps_ui_renderer_add_panel(r, rect.x, rect.y, thickness, rect.height, color, NULL);
    }
    if (engine_result_is_ok(res)) {
        res = fps_ui_renderer_add_panel(r, rect.x + rect.width - thickness, rect.y, thickness, rect.height, color, NULL);
    }
    return res;
}

EngineResult fps_ui_minimap_build(const FpsUiHudWidgetsContext *ctx)
{
    if (ctx == NULL || ctx->renderer == NULL || ctx->snapshot == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (ctx->snapshot->minimap_hidden) {
        return ENGINE_RESULT_OK;
    }
    FpsUiRenderer *r = ctx->renderer;
    const UiRect *mr = &r->layout.minimap_rect;
    if (mr->width <= FPS_UI_MINIMAP_F32_ZERO || mr->height <= FPS_UI_MINIMAP_F32_ZERO) {
        return ENGINE_RESULT_OK;
    }

    FpsMinimapFrame frame = {0};
    EngineResult res = fps_minimap_build_frame(ctx->snapshot, *mr, &frame);
    if (engine_result_is_error(res)) return res;

    res = fps_ui_renderer_add_panel(r, mr->x, mr->y, mr->width, mr->height, FPS_UI_MINIMAP_BG_COLOR, NULL);
    if (engine_result_is_error(res)) return res;

    FpsMinimapFloorplan fp = {0};
    if (engine_result_is_ok(fps_minimap_floorplan_compute(ctx->snapshot, &ctx->snapshot->hospital, *mr, FPS_MINIMAP_RADAR_RADIUS, &fp))) {
        res = fps_minimap_floorplan_draw(r, &fp);
        if (engine_result_is_error(res)) return res;
    }

    res = draw_rect_outline(r, *mr, FPS_UI_MINIMAP_BORDER_WIDTH, FPS_UI_MINIMAP_BORDER_COLOR);
    if (engine_result_is_error(res)) return res;

    float cx = frame.center.x;
    float cy = frame.center.y;
    res = fps_ui_renderer_add_panel(
        r, mr->x, cy - (FPS_UI_MINIMAP_CROSS_THICKNESS * FPS_UI_MINIMAP_F32_HALF),
        mr->width, FPS_UI_MINIMAP_CROSS_THICKNESS, FPS_UI_MINIMAP_CROSS_COLOR, NULL);
    if (engine_result_is_error(res)) return res;

    res = fps_ui_renderer_add_panel(
        r, cx - (FPS_UI_MINIMAP_CROSS_THICKNESS * FPS_UI_MINIMAP_F32_HALF), mr->y,
        FPS_UI_MINIMAP_CROSS_THICKNESS, mr->height, FPS_UI_MINIMAP_CROSS_COLOR, NULL);
    if (engine_result_is_error(res)) return res;

    for (uint32_t i = INDEX_FIRST; i < frame.blip_count; ++i) {
        if (!frame.blips[i].is_visible) continue;
        Vec4 col = (frame.blips[i].kind == FPS_MINIMAP_BLIP_KIND_MONSTER)
            ? FPS_UI_MINIMAP_MONSTER_COLOR : FPS_UI_MINIMAP_PICKUP_COLOR;
        float bx = frame.blips[i].screen_pos.x - FPS_UI_MINIMAP_BLIP_HALF_SIZE;
        float by = frame.blips[i].screen_pos.y - FPS_UI_MINIMAP_BLIP_HALF_SIZE;
        res = fps_ui_renderer_add_panel(r, bx, by, FPS_UI_MINIMAP_BLIP_SIZE, FPS_UI_MINIMAP_BLIP_SIZE, col, NULL);
        if (engine_result_is_error(res)) return res;
    }

    float dot_half = FPS_UI_MINIMAP_PLAYER_DOT_DIM * FPS_UI_MINIMAP_F32_HALF;
    res = fps_ui_renderer_add_panel(
        r, cx - dot_half, cy - dot_half,
        FPS_UI_MINIMAP_PLAYER_DOT_DIM, FPS_UI_MINIMAP_PLAYER_DOT_DIM,
        FPS_UI_MINIMAP_PLAYER_COLOR, NULL);
    if (engine_result_is_error(res)) return res;

    float dir_x = sinf(frame.player_yaw);
    float dir_y = -cosf(frame.player_yaw);
    float tip_x = cx + (dir_x * FPS_UI_MINIMAP_PLAYER_ARROW_LEN) - (FPS_UI_MINIMAP_PLAYER_ARROW_W * FPS_UI_MINIMAP_F32_HALF);
    float tip_y = cy + (dir_y * FPS_UI_MINIMAP_PLAYER_ARROW_LEN) - (FPS_UI_MINIMAP_PLAYER_ARROW_W * FPS_UI_MINIMAP_F32_HALF);
    res = fps_ui_renderer_add_panel(
        r, tip_x, tip_y,
        FPS_UI_MINIMAP_PLAYER_ARROW_W, FPS_UI_MINIMAP_PLAYER_ARROW_W,
        FPS_UI_MINIMAP_PLAYER_COLOR, NULL);

    return res;
}
