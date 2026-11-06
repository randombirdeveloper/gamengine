#include "game/fps_ui_loadout.h"
#include "core/core_defs.h"
#include "game/fps_defs.h"
#include "game/fps_hud_layout_defs.h"
#include "game/fps_ui_loadout_defs.h"
#include "game/fps_ui_renderer.h"
#include "game/fps_weapon_defs.h"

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

static EngineResult draw_badge_number(
    FpsUiRenderer *r, uint32_t slot, float x, float y, Vec4 col)
{
    if (slot == INDEX_FIRST) {
        EngineResult res = fps_ui_renderer_add_panel(r, x + 2.0f, y, 2.0f, 8.0f, col, NULL);
        if (engine_result_is_ok(res)) res = fps_ui_renderer_add_panel(r, x, y + 2.0f, 2.0f, 2.0f, col, NULL);
        if (engine_result_is_ok(res)) res = fps_ui_renderer_add_panel(r, x, y + 6.0f, 6.0f, 2.0f, col, NULL);
        return res;
    }
    EngineResult res = fps_ui_renderer_add_panel(r, x, y, 6.0f, 2.0f, col, NULL);
    if (engine_result_is_ok(res)) res = fps_ui_renderer_add_panel(r, x + 4.0f, y + 2.0f, 2.0f, 2.0f, col, NULL);
    if (engine_result_is_ok(res)) res = fps_ui_renderer_add_panel(r, x, y + 3.0f, 6.0f, 2.0f, col, NULL);
    if (engine_result_is_ok(res)) res = fps_ui_renderer_add_panel(r, x, y + 5.0f, 2.0f, 2.0f, col, NULL);
    if (engine_result_is_ok(res)) res = fps_ui_renderer_add_panel(r, x, y + 6.0f, 6.0f, 2.0f, col, NULL);
    return res;
}

static EngineResult draw_weapon_silhouette(
    FpsUiRenderer *r, uint32_t weapon_type, float cx, float cy, Vec4 col)
{
    EngineResult res = ENGINE_RESULT_OK;
    switch (weapon_type) {
        case FPS_WEAPON_AK47:
            res = fps_ui_renderer_add_panel(r, cx - 10.0f, cy, 14.0f, 4.0f, col, NULL);
            if (engine_result_is_ok(res)) res = fps_ui_renderer_add_panel(r, cx + 4.0f, cy + 1.0f, 10.0f, 2.0f, col, NULL);
            if (engine_result_is_ok(res)) res = fps_ui_renderer_add_panel(r, cx - 2.0f, cy + 4.0f, 3.0f, 5.0f, col, NULL);
            if (engine_result_is_ok(res)) res = fps_ui_renderer_add_panel(r, cx - 16.0f, cy + 1.0f, 6.0f, 3.0f, col, NULL);
            break;
        case FPS_WEAPON_P90:
            res = fps_ui_renderer_add_panel(r, cx - 10.0f, cy - 1.0f, 20.0f, 6.0f, col, NULL);
            if (engine_result_is_ok(res)) res = fps_ui_renderer_add_panel(r, cx - 6.0f, cy - 3.0f, 14.0f, 2.0f, col, NULL);
            if (engine_result_is_ok(res)) res = fps_ui_renderer_add_panel(r, cx + 5.0f, cy + 5.0f, 3.0f, 4.0f, col, NULL);
            break;
        case FPS_WEAPON_GLOCK:
            res = fps_ui_renderer_add_panel(r, cx - 4.0f, cy - 1.0f, 12.0f, 4.0f, col, NULL);
            if (engine_result_is_ok(res)) res = fps_ui_renderer_add_panel(r, cx - 4.0f, cy + 3.0f, 4.0f, 7.0f, col, NULL);
            break;
        case FPS_WEAPON_SHOTGUN:
            res = fps_ui_renderer_add_panel(r, cx - 10.0f, cy - 1.0f, 24.0f, 2.0f, col, NULL);
            if (engine_result_is_ok(res)) res = fps_ui_renderer_add_panel(r, cx - 4.0f, cy + 1.0f, 16.0f, 2.0f, col, NULL);
            if (engine_result_is_ok(res)) res = fps_ui_renderer_add_panel(r, cx - 16.0f, cy, 8.0f, 4.0f, col, NULL);
            break;
        case FPS_WEAPON_SNIPER:
            res = fps_ui_renderer_add_panel(r, cx - 8.0f, cy + 1.0f, 26.0f, 2.0f, col, NULL);
            if (engine_result_is_ok(res)) res = fps_ui_renderer_add_panel(r, cx - 4.0f, cy - 3.0f, 14.0f, 2.0f, col, NULL);
            if (engine_result_is_ok(res)) res = fps_ui_renderer_add_panel(r, cx, cy - 1.0f, 2.0f, 2.0f, col, NULL);
            if (engine_result_is_ok(res)) res = fps_ui_renderer_add_panel(r, cx - 16.0f, cy + 1.0f, 8.0f, 3.0f, col, NULL);
            break;
        default:
            break;
    }
    return res;
}

EngineResult fps_ui_loadout_build(const FpsUiHudWidgetsContext *ctx)
{
    if (ctx == NULL || ctx->renderer == NULL || ctx->snapshot == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsUiRenderer *r = ctx->renderer;
    const FpsWeaponInventory *w = &ctx->snapshot->weapons;
    const UiRect *lr = &r->layout.loadout_rect;
    if (lr->width <= FPS_UI_LOADOUT_F32_ZERO || lr->height <= FPS_UI_LOADOUT_F32_ZERO) {
        return ENGINE_RESULT_OK;
    }

    uint32_t slot_weapons[FPS_HUD_LOADOUT_CARD_COUNT] = {
        w->loadout[FPS_LOADOUT_SLOT_PRIMARY],
        w->loadout[FPS_LOADOUT_SLOT_SECONDARY]
    };

    for (uint32_t slot = INDEX_FIRST; slot < FPS_HUD_LOADOUT_CARD_COUNT; slot += U32_ONE) {
        uint32_t weapon_type = slot_weapons[slot];
        bool is_empty = (weapon_type == FPS_LOADOUT_SLOT_NONE || weapon_type >= FPS_WEAPON_COUNT || !w->slots[weapon_type].is_unlocked);
        bool is_active = (!is_empty && weapon_type == w->active_slot);
        UiRect card = r->layout.loadout_card_rects[slot];

        Vec4 bg_col = is_empty ? FPS_UI_LOADOUT_EMPTY_BG : FPS_UI_LOADOUT_BG_COLOR;
        EngineResult res = fps_ui_renderer_add_panel(r, card.x, card.y, card.width, card.height, bg_col, NULL);
        if (engine_result_is_error(res)) return res;

        Vec4 border_col = is_active ? FPS_UI_LOADOUT_ACTIVE_BORDER : FPS_UI_LOADOUT_INACTIVE_BORDER;
        res = draw_rect_outline(r, card, FPS_UI_LOADOUT_BORDER_WIDTH, border_col);
        if (engine_result_is_error(res)) return res;

        res = draw_badge_number(r, slot, card.x + FPS_UI_LOADOUT_CARD_PAD, card.y + FPS_UI_LOADOUT_CARD_PAD, FPS_UI_LOADOUT_BADGE_COLOR);
        if (engine_result_is_error(res)) return res;

        if (!is_empty) {
            float cx = card.x + (card.width * FPS_UI_LOADOUT_F32_HALF) + 6.0f;
            float cy = card.y + (card.height * FPS_UI_LOADOUT_F32_HALF);
            Vec4 sil_col = is_active ? FPS_UI_LOADOUT_SILHOUETTE_ACTIVE : FPS_UI_LOADOUT_SILHOUETTE_INACTIVE;
            res = draw_weapon_silhouette(r, weapon_type, cx, cy, sil_col);
            if (engine_result_is_error(res)) return res;
        } else {
            float cx = card.x + (card.width * FPS_UI_LOADOUT_F32_HALF) + 4.0f;
            float cy = card.y + (card.height * FPS_UI_LOADOUT_F32_HALF);
            res = fps_ui_renderer_add_panel(r, cx - 6.0f, cy - 1.0f, 12.0f, 2.0f, FPS_UI_LOADOUT_EMPTY_TEXT_COLOR, NULL);
            if (engine_result_is_error(res)) return res;
        }
    }
    return ENGINE_RESULT_OK;
}
