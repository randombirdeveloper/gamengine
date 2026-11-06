#include "game/fps_weapon_thumbnails.h"
#include "core/core_defs.h"
#include "game/fps_defs.h"
#include "game/fps_ui_renderer.h"

static EngineResult p(FpsUiRenderer *r, float cx, float cy, float sc, float ox, float oy, float w, float h, Vec4 col)
{
    return fps_ui_renderer_add_panel(r, cx + (ox * sc), cy + (oy * sc), w * sc, h * sc, col, NULL);
}

static EngineResult draw_knife(FpsUiRenderer *r, float cx, float cy, float sc, Vec4 col, Vec4 ac)
{
    EngineResult res = p(r, cx, cy, sc, -18.0f, -2.0f, 22.0f, 3.0f, col);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, -16.0f, 1.0f, 20.0f, 2.0f, col);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, 4.0f, -2.0f, 5.0f, 2.0f, col);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, -12.0f, -1.0f, 14.0f, 1.0f, ac);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, -20.0f, -5.0f, 3.0f, 10.0f, ac);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, -32.0f, -2.0f, 12.0f, 5.0f, col);
    return res;
}

static EngineResult draw_glock(FpsUiRenderer *r, float cx, float cy, float sc, Vec4 col, Vec4 ac)
{
    EngineResult res = p(r, cx, cy, sc, -14.0f, -6.0f, 28.0f, 6.0f, col);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, 11.0f, -8.0f, 2.0f, 2.0f, ac);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, -13.0f, -8.0f, 3.0f, 2.0f, ac);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, -2.0f, -6.0f, 6.0f, 2.0f, FPS_THUMB_COLOR_DARK_CUT);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, -14.0f, 0.0f, 26.0f, 3.0f, col);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, -2.0f, 3.0f, 9.0f, 2.0f, col);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, -12.0f, 2.0f, 8.0f, 11.0f, col);
    return res;
}

static EngineResult draw_shotgun(FpsUiRenderer *r, float cx, float cy, float sc, Vec4 col, Vec4 ac)
{
    EngineResult res = p(r, cx, cy, sc, -18.0f, -4.0f, 38.0f, 3.0f, col);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, -14.0f, -1.0f, 30.0f, 3.0f, col);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, -6.0f, -6.0f, 18.0f, 2.0f, ac);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, 2.0f, -2.0f, 12.0f, 5.0f, ac);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, -18.0f, -5.0f, 14.0f, 8.0f, col);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, -18.0f, 3.0f, 6.0f, 9.0f, col);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, -32.0f, -3.0f, 14.0f, 3.0f, col);
    return res;
}

static EngineResult draw_ak47(FpsUiRenderer *r, float cx, float cy, float sc, Vec4 col, Vec4 ac)
{
    Vec4 wood = FPS_THUMB_COLOR_WOOD;
    EngineResult res = p(r, cx, cy, sc, -8.0f, -2.0f, 34.0f, 2.0f, col);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, 21.0f, -6.0f, 3.0f, 5.0f, ac);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, -6.0f, -5.0f, 18.0f, 3.0f, col);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, -4.0f, -5.0f, 14.0f, 6.0f, wood);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, -20.0f, -4.0f, 15.0f, 7.0f, col);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, -10.0f, 3.0f, 6.0f, 9.0f, col);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, -20.0f, 3.0f, 5.0f, 8.0f, wood);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, -34.0f, -2.0f, 14.0f, 6.0f, wood);
    return res;
}

static EngineResult draw_p90(FpsUiRenderer *r, float cx, float cy, float sc, Vec4 col, Vec4 ac)
{
    Vec4 mag = FPS_THUMB_COLOR_P90_MAG;
    EngineResult res = p(r, cx, cy, sc, -22.0f, -2.0f, 36.0f, 10.0f, col);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, 14.0f, -1.0f, 5.0f, 3.0f, ac);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, -4.0f, -8.0f, 12.0f, 4.0f, col);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, -2.0f, -7.0f, 8.0f, 2.0f, FPS_THUMB_COLOR_SCOPE_GLASS);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, -18.0f, -4.0f, 22.0f, 3.0f, mag);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, 4.0f, 1.0f, 5.0f, 5.0f, FPS_THUMB_COLOR_DARK_CUT);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, -8.0f, 2.0f, 6.0f, 5.0f, FPS_THUMB_COLOR_DARK_CUT);
    return res;
}

static EngineResult draw_sniper(FpsUiRenderer *r, float cx, float cy, float sc, Vec4 col, Vec4 ac)
{
    EngineResult res = p(r, cx, cy, sc, -10.0f, -2.0f, 44.0f, 3.0f, col);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, 34.0f, -4.0f, 4.0f, 6.0f, ac);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, 18.0f, 1.0f, 12.0f, 2.0f, ac);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, -12.0f, -7.0f, 20.0f, 3.0f, col);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, -3.0f, -10.0f, 3.0f, 3.0f, ac);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, -16.0f, -3.0f, 16.0f, 6.0f, col);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, -6.0f, 3.0f, 6.0f, 5.0f, col);
    if (engine_result_is_ok(res)) res = p(r, cx, cy, sc, -32.0f, -2.0f, 16.0f, 6.0f, col);
    return res;
}

EngineResult fps_weapon_thumbnail_draw(
    FpsUiRenderer *r, uint32_t weapon_type, float cx, float cy, float scale, Vec4 col, bool is_active)
{
    if (r == NULL || scale <= FPS_THUMB_F32_ZERO) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    Vec4 ac = is_active ? FPS_THUMB_COLOR_HIGHLIGHT : FPS_THUMB_COLOR_STEEL_DARK;
    switch (weapon_type) {
        case FPS_WEAPON_AK47: return draw_ak47(r, cx, cy, scale, col, ac);
        case FPS_WEAPON_P90: return draw_p90(r, cx, cy, scale, col, ac);
        case FPS_WEAPON_GLOCK: return draw_glock(r, cx, cy, scale, col, ac);
        case FPS_WEAPON_KNIFE: return draw_knife(r, cx, cy, scale, col, ac);
        case FPS_WEAPON_SHOTGUN: return draw_shotgun(r, cx, cy, scale, col, ac);
        case FPS_WEAPON_SNIPER: return draw_sniper(r, cx, cy, scale, col, ac);
        default: return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
}
