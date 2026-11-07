#include "game/fps_ui_loadout.h"
#include "core/core_defs.h"
#include "game/fps_defs.h"
#include "game/fps_hud_layout_defs.h"
#include "game/fps_ui_loadout_defs.h"
#include "game/fps_ui_renderer.h"
#include "game/fps_weapon_defs.h"
#include "game/fps_weapon_thumbnails.h"
#include "game/fps_shop_defs.h"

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
        EngineResult res = fps_ui_renderer_add_panel(r, x + FPS_UI_LOADOUT_F32_TWO, y, FPS_UI_LOADOUT_F32_TWO, FPS_UI_LOADOUT_F32_EIGHT, col, NULL);
        if (engine_result_is_ok(res)) res = fps_ui_renderer_add_panel(r, x, y + FPS_UI_LOADOUT_F32_TWO, FPS_UI_LOADOUT_F32_TWO, FPS_UI_LOADOUT_F32_TWO, col, NULL);
        if (engine_result_is_ok(res)) res = fps_ui_renderer_add_panel(r, x, y + FPS_UI_LOADOUT_F32_SIX, FPS_UI_LOADOUT_F32_SIX, FPS_UI_LOADOUT_F32_TWO, col, NULL);
        return res;
    }
    EngineResult res = fps_ui_renderer_add_panel(r, x, y, FPS_UI_LOADOUT_F32_SIX, FPS_UI_LOADOUT_F32_TWO, col, NULL);
    if (engine_result_is_ok(res)) res = fps_ui_renderer_add_panel(r, x + FPS_UI_LOADOUT_F32_FOUR, y + FPS_UI_LOADOUT_F32_TWO, FPS_UI_LOADOUT_F32_TWO, FPS_UI_LOADOUT_F32_TWO, col, NULL);
    if (engine_result_is_ok(res)) res = fps_ui_renderer_add_panel(r, x, y + FPS_UI_LOADOUT_F32_THREE, FPS_UI_LOADOUT_F32_SIX, FPS_UI_LOADOUT_F32_TWO, col, NULL);
    if (engine_result_is_ok(res)) res = fps_ui_renderer_add_panel(r, x, y + FPS_UI_LOADOUT_F32_FIVE, FPS_UI_LOADOUT_F32_TWO, FPS_UI_LOADOUT_F32_TWO, col, NULL);
    if (engine_result_is_ok(res)) res = fps_ui_renderer_add_panel(r, x, y + FPS_UI_LOADOUT_F32_SIX, FPS_UI_LOADOUT_F32_SIX, FPS_UI_LOADOUT_F32_TWO, col, NULL);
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
            float cx = card.x + (card.width * FPS_UI_LOADOUT_F32_HALF) + FPS_UI_LOADOUT_F32_SIX;
            float cy = card.y + (card.height * FPS_UI_LOADOUT_F32_HALF);
            Vec4 sil_col = is_active ? FPS_UI_LOADOUT_SILHOUETTE_ACTIVE : FPS_UI_LOADOUT_SILHOUETTE_INACTIVE;
            static const uint32_t image_slots[] = {FPS_SHOP_ITEM_AK47, FPS_SHOP_ITEM_COUNT, FPS_SHOP_ITEM_GLOCK,
                FPS_SHOP_ITEM_COUNT, FPS_SHOP_ITEM_SHOTGUN, FPS_SHOP_ITEM_SNIPER};
            uint32_t image_slot = weapon_type < FPS_WEAPON_COUNT ? image_slots[weapon_type] : FPS_SHOP_ITEM_COUNT;
            if (image_slot < FPS_SHOP_ITEM_COUNT && rhi_texture_handle_is_valid(r->shop_images[image_slot])) {
                UiTransform transform = {.rect = card};
                uint32_t widget = UI_WIDGET_INVALID_INDEX;
                res = ui_widget_tree_create_panel(&r->tree, UI_WIDGET_INVALID_INDEX, &transform, FPS_UI_COLOR_WHITE, &widget);
                if (res == ENGINE_RESULT_OK) { r->tree.widgets[widget].texture = r->shop_images[image_slot]; }
            } else { res = fps_weapon_thumbnail_draw(r, weapon_type, cx, cy, FPS_UI_LOADOUT_THUMB_SCALE, sil_col, is_active); }
            if (engine_result_is_error(res)) return res;
        } else {
            float cx = card.x + (card.width * FPS_UI_LOADOUT_F32_HALF) + FPS_UI_LOADOUT_F32_FOUR;
            float cy = card.y + (card.height * FPS_UI_LOADOUT_F32_HALF);
            res = fps_ui_renderer_add_panel(r, cx - FPS_UI_LOADOUT_F32_SIX, cy - FPS_UI_LOADOUT_F32_ONE, FPS_UI_LOADOUT_F32_TWELVE, FPS_UI_LOADOUT_F32_TWO, FPS_UI_LOADOUT_EMPTY_TEXT_COLOR, NULL);
            if (engine_result_is_error(res)) return res;
        }
    }
    return ENGINE_RESULT_OK;
}
