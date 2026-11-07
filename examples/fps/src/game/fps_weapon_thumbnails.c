#include "game/fps_weapon_thumbnails.h"
#include "core/core_defs.h"
#include "game/fps_defs.h"
#include "game/fps_ui_renderer.h"

static Vec4 resolve_thumb_color(uint32_t slot, Vec4 col, Vec4 ac)
{
    if (slot == FPS_THUMB_COLOR_SLOT_AC) { return ac; }
    if (slot == FPS_THUMB_COLOR_SLOT_DARK) { return FPS_THUMB_COLOR_DARK_CUT; }
    if (slot == FPS_THUMB_COLOR_SLOT_WOOD) { return FPS_THUMB_COLOR_WOOD; }
    if (slot == FPS_THUMB_COLOR_SLOT_MAG) { return FPS_THUMB_COLOR_P90_MAG; }
    if (slot == FPS_THUMB_COLOR_SLOT_GLASS) { return FPS_THUMB_COLOR_SCOPE_GLASS; }
    return col;
}

static EngineResult draw_parts(
    FpsUiRenderer *r, float cx, float cy, float sc,
    const FpsThumbPart *parts, size_t count, Vec4 col, Vec4 ac)
{
    for (size_t i = INDEX_FIRST; i < count; ++i) {
        Vec4 part_col = resolve_thumb_color(parts[i].color_slot, col, ac);
        EngineResult res = fps_ui_renderer_add_panel(
            r, cx + (parts[i].ox * sc), cy + (parts[i].oy * sc),
            parts[i].w * sc, parts[i].h * sc, part_col, NULL);
        if (engine_result_is_error(res)) { return res; }
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_weapon_thumbnail_draw(
    FpsUiRenderer *r, uint32_t weapon_type, float cx, float cy, float scale, Vec4 col, bool is_active)
{
    if (r == NULL || scale <= FPS_THUMB_F32_ZERO) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    static const FpsThumbPart s_knife[FPS_THUMB_KNIFE_COUNT] = FPS_THUMB_KNIFE_PARTS;
    static const FpsThumbPart s_glock[FPS_THUMB_GLOCK_COUNT] = FPS_THUMB_GLOCK_PARTS;
    static const FpsThumbPart s_shotgun[FPS_THUMB_SHOTGUN_COUNT] = FPS_THUMB_SHOTGUN_PARTS;
    static const FpsThumbPart s_ak47[FPS_THUMB_AK47_COUNT] = FPS_THUMB_AK47_PARTS;
    static const FpsThumbPart s_p90[FPS_THUMB_P90_COUNT] = FPS_THUMB_P90_PARTS;
    static const FpsThumbPart s_sniper[FPS_THUMB_SNIPER_COUNT] = FPS_THUMB_SNIPER_PARTS;
    Vec4 ac = is_active ? FPS_THUMB_COLOR_HIGHLIGHT : FPS_THUMB_COLOR_STEEL_DARK;
    switch (weapon_type) {
        case FPS_WEAPON_AK47: return draw_parts(r, cx, cy, scale, s_ak47, FPS_THUMB_AK47_COUNT, col, ac);
        case FPS_WEAPON_P90: return draw_parts(r, cx, cy, scale, s_p90, FPS_THUMB_P90_COUNT, col, ac);
        case FPS_WEAPON_GLOCK: return draw_parts(r, cx, cy, scale, s_glock, FPS_THUMB_GLOCK_COUNT, col, ac);
        case FPS_WEAPON_KNIFE: return draw_parts(r, cx, cy, scale, s_knife, FPS_THUMB_KNIFE_COUNT, col, ac);
        case FPS_WEAPON_SHOTGUN: return draw_parts(r, cx, cy, scale, s_shotgun, FPS_THUMB_SHOTGUN_COUNT, col, ac);
        case FPS_WEAPON_SNIPER: return draw_parts(r, cx, cy, scale, s_sniper, FPS_THUMB_SNIPER_COUNT, col, ac);
        default: return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
}
