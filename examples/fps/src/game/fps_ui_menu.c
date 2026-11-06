#include "game/fps_ui_menu.h"
#include <stdio.h>
#include <string.h>
#include "core/core_defs.h"
#include "game/fps_control_bindings.h"
#include "game/fps_control_bindings_defs.h"
#include "game/fps_hud_texts.h"
#include "game/fps_shop.h"
#include "game/fps_ui_shop_view.h"
#include "game/fps_ui_frontend.h"
#include "game/fps_ui_menu_draw.h"
#include "game/fps_ui_settings_view_draw.h"
#include "input/input_binding_prompt.h"

EngineResult fps_ui_menu_init(FpsUiMenu *m)
{
    if (m == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    memset(m, (int)FPS_MENU_U32_ZERO, sizeof(*m));
    m->selected_index = FPS_MENU_INDEX_NONE;
    m->hovered_index = FPS_MENU_INDEX_NONE;
    engine_result_ignore(fps_ui_menu_prefs_default(&m->prefs));
    engine_result_ignore(fps_ui_settings_view_init(&m->settings_view, NULL));
    m->is_initialized = true;
    return ENGINE_RESULT_OK;
}

static void add_item(FpsUiMenu *m, FpsMenuItemId id, FpsMenuAction act, const char *lbl)
{
    if (m->item_count >= FPS_MENU_MAX_ITEMS) return;
    FpsUiMenuItem *it = &m->items[m->item_count++];
    it->id = id;
    it->action = act;
    snprintf(it->label, sizeof(it->label), FPS_MENU_FMT_STR, lbl != NULL ? lbl : FPS_MENU_FMT_STR);
}

static const char *txt(const FpsHudTexts *t, FpsHudTextId id, const char *def)
{
    const char *v = fps_hud_text(t, id);
    return v != NULL ? v : def;
}

EngineResult fps_ui_menu_set_screen_localized(FpsUiMenu *m, FpsMenuScreen sc, const struct FpsHudTexts *texts)
{
    if (m == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (texts != NULL) m->texts = texts;
    const struct FpsHudTexts *at = texts != NULL ? texts : m->texts;
    if (sc != FPS_MENU_SCREEN_NONE && sc != FPS_MENU_SCREEN_HELP && sc != FPS_MENU_SCREEN_SETTINGS && sc != FPS_MENU_SCREEN_SAVE_SLOTS && sc != FPS_MENU_SCREEN_SHOP) m->return_screen = sc;
    m->active_screen = sc;
    m->item_count = FPS_MENU_U32_ZERO;
    m->selected_index = FPS_MENU_INDEX_NONE;
    m->hovered_index = FPS_MENU_INDEX_NONE;
    m->is_mouse_pressed = false;
    bool is_tr = (strcmp(m->prefs.locale, FPS_MENU_LOCALE_TR) == (int)FPS_MENU_U32_ZERO);
    const char *lang_lbl = txt(at, is_tr ? FPS_HUD_MENU_LANG_TR : FPS_HUD_MENU_LANG_EN, is_tr ? FPS_MENU_TEXT_LANG_TR : FPS_MENU_TEXT_LANG_EN);
    if (sc == FPS_MENU_SCREEN_PAUSE) {
        add_item(m, FPS_MENU_ITEM_RESUME, FPS_MENU_ACTION_RESUME, txt(at, FPS_HUD_MENU_RESUME, FPS_MENU_TEXT_RESUME));
        add_item(m, FPS_MENU_ITEM_RESTART, FPS_MENU_ACTION_RESTART, txt(at, FPS_HUD_MENU_RESTART, FPS_MENU_TEXT_RESTART));
        add_item(m, FPS_MENU_ITEM_SETTINGS, FPS_MENU_ACTION_OPEN_SETTINGS, txt(at, FPS_HUD_MENU_SETTINGS, FPS_MENU_TEXT_SETTINGS));
        add_item(m, FPS_MENU_ITEM_HELP, FPS_MENU_ACTION_OPEN_HELP, txt(at, FPS_HUD_MENU_HELP, FPS_MENU_TEXT_HELP));
        add_item(m, FPS_MENU_ITEM_SAVE_GAME, FPS_MENU_ACTION_OPEN_SAVE_SLOTS, txt(at, FPS_HUD_MENU_SAVE, FPS_MENU_TEXT_SAVE_GAME));
        add_item(m, FPS_MENU_ITEM_EXIT, FPS_MENU_ACTION_EXIT_GAME, txt(at, FPS_HUD_LANDING_EXIT, FPS_MENU_TEXT_EXIT));
    } else if (sc == FPS_MENU_SCREEN_LANDING) {
        if (m->has_save) {
            add_item(m, FPS_MENU_ITEM_CONTINUE, FPS_MENU_ACTION_CONTINUE, txt(at, FPS_HUD_LANDING_CONTINUE, FPS_MENU_TEXT_CONTINUE));
        }
        add_item(m, FPS_MENU_ITEM_NEW_GAME, FPS_MENU_ACTION_NEW_GAME, txt(at, FPS_HUD_LANDING_NEW_GAME, FPS_MENU_TEXT_NEW_GAME));
        add_item(m, FPS_MENU_ITEM_LOAD_GAME, FPS_MENU_ACTION_OPEN_LOAD_SLOTS, txt(at, FPS_HUD_LANDING_LOAD_GAME, FPS_MENU_TEXT_LOAD_GAME));
        add_item(m, FPS_MENU_ITEM_SETTINGS, FPS_MENU_ACTION_OPEN_SETTINGS, txt(at, FPS_HUD_MENU_SETTINGS, FPS_MENU_TEXT_SETTINGS));
        add_item(m, FPS_MENU_ITEM_EXIT, FPS_MENU_ACTION_EXIT_GAME, txt(at, FPS_HUD_LANDING_EXIT, FPS_MENU_TEXT_EXIT));
    } else if (sc == FPS_MENU_SCREEN_SAVE_SLOTS) {
        for (uint32_t i = FPS_MENU_U32_ZERO; i < FPS_SAVE_SLOT_COUNT; ++i) {
            char sbuf[FPS_MENU_LABEL_CAP] = {0};
            if (m->slot_metas[i].is_occupied) {
                snprintf(sbuf, sizeof(sbuf), FPS_MENU_FMT_SLOT_ENTRY, i + FPS_MENU_U32_ONE, m->slot_metas[i].location_name);
            } else {
                snprintf(sbuf, sizeof(sbuf), FPS_MENU_FMT_SLOT_ENTRY, i + FPS_MENU_U32_ONE, txt(at, FPS_HUD_LANDING_SLOT_EMPTY, FPS_SAVE_EMPTY_LOC));
            }
            add_item(m, (FpsMenuItemId)(FPS_MENU_ITEM_SLOT_0 + i), (FpsMenuAction)(FPS_MENU_ACTION_SELECT_SLOT_0 + i), sbuf);
        }
        add_item(m, FPS_MENU_ITEM_BACK, FPS_MENU_ACTION_BACK, txt(at, FPS_HUD_MENU_BACK, FPS_MENU_TEXT_BACK));
    } else if (sc == FPS_MENU_SCREEN_SHOP) {
        for (uint32_t i = FPS_MENU_U32_ZERO; i < FPS_SHOP_ITEM_COUNT; ++i) {
            const FpsShopEntry *entry = fps_shop_get_entry((FpsShopItemId)i);
            if (entry != NULL) {
                char ibuf[FPS_MENU_LABEL_CAP] = {0};
                snprintf(ibuf, sizeof(ibuf), FPS_MENU_FMT_SHOP_ITEM, entry->name, entry->price);
                add_item(m, (FpsMenuItemId)(FPS_MENU_ITEM_SHOP_BASE + i), (FpsMenuAction)(FPS_MENU_ACTION_SHOP_BUY_BASE + i), ibuf);
            }
        }
        add_item(m, FPS_MENU_ITEM_BACK, FPS_MENU_ACTION_BACK, txt(at, FPS_HUD_MENU_BACK, FPS_MENU_TEXT_BACK));
    } else if (sc == FPS_MENU_SCREEN_HELP) {
        add_item(m, FPS_MENU_ITEM_BACK, FPS_MENU_ACTION_BACK, txt(at, FPS_HUD_MENU_BACK, FPS_MENU_TEXT_BACK));
    } else if (sc == FPS_MENU_SCREEN_GAME_OVER || sc == FPS_MENU_SCREEN_VICTORY) {
        add_item(m, FPS_MENU_ITEM_RESTART, FPS_MENU_ACTION_RESTART, txt(at, FPS_HUD_MENU_RESTART, FPS_MENU_TEXT_RESTART));
        add_item(m, FPS_MENU_ITEM_LANGUAGE, FPS_MENU_ACTION_TOGGLE_LANGUAGE, lang_lbl);
    }
    if (m->item_count > FPS_MENU_U32_ZERO) m->selected_index = (int32_t)FPS_MENU_U32_ZERO;
    return fps_ui_menu_layout(m, m->canvas_width, m->canvas_height);
}

EngineResult fps_ui_menu_set_screen(FpsUiMenu *m, FpsMenuScreen sc)
{
    return fps_ui_menu_set_screen_localized(m, sc, m != NULL ? m->texts : NULL);
}

static float compute_card_scale(const FpsUiMenu *m)
{
    float raw_sc = m->prefs.text_scale > FPS_MENU_F32_ZERO ? m->prefs.text_scale : FPS_MENU_DEFAULT_SCALE;
    if (m->card_rect.width <= FPS_MENU_F32_ZERO || m->card_rect.height <= FPS_MENU_F32_ZERO) return raw_sc;
    float ref_w = FPS_MENU_CARD_W, ref_h = FPS_MENU_CARD_H;
    if (m->active_screen == FPS_MENU_SCREEN_HELP) { ref_w = FPS_MENU_HELP_CARD_W; }
    else if (m->active_screen == FPS_MENU_SCREEN_LANDING) { ref_w = FPS_MENU_LANDING_CARD_W; ref_h = FPS_MENU_LANDING_CARD_H; }
    else if (m->active_screen == FPS_MENU_SCREEN_SAVE_SLOTS) { ref_w = FPS_MENU_SLOTS_CARD_W; ref_h = FPS_MENU_SLOTS_CARD_H; }
    float sx = m->card_rect.width / ref_w, sy = m->card_rect.height / ref_h;
    return sx < sy ? sx : sy;
}

EngineResult fps_ui_menu_layout(FpsUiMenu *m, float w, float h)
{
    if (m == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    m->canvas_width = w;
    m->canvas_height = h;
    if (m->active_screen == FPS_MENU_SCREEN_SHOP && w > FPS_MENU_F32_ZERO && h > FPS_MENU_F32_ZERO) { return fps_ui_shop_view_layout(m, w, h); }
    if (m->active_screen == FPS_MENU_SCREEN_SETTINGS) {
        return fps_ui_settings_view_layout(&m->settings_view, w, h);
    }
    if (m->active_screen != FPS_MENU_SCREEN_NONE && m->active_screen != FPS_MENU_SCREEN_HELP && w > FPS_MENU_F32_ZERO && h > FPS_MENU_F32_ZERO) {
        return fps_ui_frontend_layout(m, w, h);
    }
    if (m->active_screen == FPS_MENU_SCREEN_NONE || w <= FPS_MENU_F32_ZERO || h <= FPS_MENU_F32_ZERO) return ENGINE_RESULT_OK;
    float raw_sc = m->prefs.text_scale > FPS_MENU_F32_ZERO ? m->prefs.text_scale : FPS_MENU_DEFAULT_SCALE;
    float ref_w = FPS_MENU_CARD_W, ref_h = FPS_MENU_CARD_H;
    if (m->active_screen == FPS_MENU_SCREEN_HELP) { ref_w = FPS_MENU_HELP_CARD_W; }
    else if (m->active_screen == FPS_MENU_SCREEN_LANDING) { ref_w = FPS_MENU_LANDING_CARD_W; ref_h = FPS_MENU_LANDING_CARD_H; }
    else if (m->active_screen == FPS_MENU_SCREEN_SAVE_SLOTS) { ref_w = FPS_MENU_SLOTS_CARD_W; ref_h = FPS_MENU_SLOTS_CARD_H; }
    else if (m->active_screen == FPS_MENU_SCREEN_SHOP) { ref_w = FPS_MENU_SHOP_CARD_W; ref_h = FPS_MENU_SHOP_CARD_H; }
    float cw = (ref_w * raw_sc > w - FPS_MENU_CARD_PAD) ? (w - FPS_MENU_CARD_PAD) : (ref_w * raw_sc);
    float ch = (ref_h * raw_sc > h - FPS_MENU_CARD_PAD) ? (h - FPS_MENU_CARD_PAD) : (ref_h * raw_sc);
    float cx = (w - cw) * FPS_MENU_F32_HALF, cy = (h - ch) * FPS_MENU_F32_HALF;
    m->card_rect = (UiRect){ cx, cy, cw, ch };
    float sc = compute_card_scale(m);
    float bw = FPS_MENU_BTN_W * sc, max_bw = cw - (FPS_MENU_CARD_PAD * FPS_MENU_F32_TWO * sc);
    if (bw > max_bw) bw = max_bw;
    float bh = (m->active_screen == FPS_MENU_SCREEN_SHOP) ? (FPS_MENU_SHOP_BTN_H * sc) : (FPS_MENU_BTN_H * sc);
    float bgap = (m->active_screen == FPS_MENU_SCREEN_SHOP) ? (FPS_MENU_SHOP_BTN_GAP * sc) : (FPS_MENU_BTN_GAP * sc);
    float bx = cx + (cw - bw) * FPS_MENU_F32_HALF;
    float first_y = (m->active_screen == FPS_MENU_SCREEN_GAME_OVER || m->active_screen == FPS_MENU_SCREEN_VICTORY) ? FPS_MENU_END_FIRST_BTN_Y : FPS_MENU_FIRST_BTN_Y;
    float by = (m->active_screen == FPS_MENU_SCREEN_HELP) ? (cy + ch - bh - (FPS_MENU_CARD_PAD * sc)) : (cy + (first_y * sc));
    for (uint32_t i = FPS_MENU_U32_ZERO; i < m->item_count; ++i) {
        m->items[i].rect = (UiRect){ bx, by + ((float)i * (bh + bgap)), bw, bh };
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_menu_nav_up(FpsUiMenu *m)
{
    if (m == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (m->active_screen == FPS_MENU_SCREEN_SETTINGS) return fps_ui_settings_view_nav_up(&m->settings_view);
    if (m->item_count == FPS_MENU_U32_ZERO) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    m->selected_index = (m->selected_index <= (int32_t)FPS_MENU_U32_ZERO) ? (int32_t)(m->item_count - FPS_MENU_U32_ONE) : (m->selected_index - (int32_t)FPS_MENU_U32_ONE);
    m->hovered_index = m->selected_index;
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_menu_nav_down(FpsUiMenu *m)
{
    if (m == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (m->active_screen == FPS_MENU_SCREEN_SETTINGS) return fps_ui_settings_view_nav_down(&m->settings_view);
    if (m->item_count == FPS_MENU_U32_ZERO) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    m->selected_index = (m->selected_index >= (int32_t)(m->item_count - FPS_MENU_U32_ONE)) ? (int32_t)FPS_MENU_U32_ZERO : (m->selected_index + (int32_t)FPS_MENU_U32_ONE);
    m->hovered_index = m->selected_index;
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_menu_adjust_left(FpsUiMenu *m)
{
    if (m == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (m->active_screen == FPS_MENU_SCREEN_SHOP) return fps_ui_shop_view_navigate(m, false);
    if (m->active_screen == FPS_MENU_SCREEN_SETTINGS) return fps_ui_settings_view_adjust_left(&m->settings_view);
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_menu_adjust_right(FpsUiMenu *m)
{
    if (m == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (m->active_screen == FPS_MENU_SCREEN_SHOP) return fps_ui_shop_view_navigate(m, true);
    if (m->active_screen == FPS_MENU_SCREEN_SETTINGS) return fps_ui_settings_view_adjust_right(&m->settings_view);
    return ENGINE_RESULT_OK;
}

static EngineResult apply_menu_action(FpsUiMenu *m, FpsMenuAction act)
{
    if (act == FPS_MENU_ACTION_OPEN_SETTINGS) return fps_ui_menu_set_screen_localized(m, FPS_MENU_SCREEN_SETTINGS, m->texts);
    if (act == FPS_MENU_ACTION_OPEN_HELP) {
        EngineResult status = fps_ui_menu_set_screen_localized(m, FPS_MENU_SCREEN_SETTINGS, m->texts);
        return status == ENGINE_RESULT_OK ? fps_ui_settings_view_set_tab(&m->settings_view, FPS_SETTINGS_TAB_CONTROLS) : status;
    }
    if (act == FPS_MENU_ACTION_OPEN_SHOP) return fps_ui_menu_set_screen_localized(m, FPS_MENU_SCREEN_SHOP, m->texts);
    if (act == FPS_MENU_ACTION_OPEN_LOAD_SLOTS) {
        m->is_saving_slots = false;
        return fps_ui_menu_set_screen_localized(m, FPS_MENU_SCREEN_SAVE_SLOTS, m->texts);
    }
    if (act == FPS_MENU_ACTION_OPEN_SAVE_SLOTS) {
        m->is_saving_slots = true;
        return fps_ui_menu_set_screen_localized(m, FPS_MENU_SCREEN_SAVE_SLOTS, m->texts);
    }
    if (act == FPS_MENU_ACTION_BACK) {
        if (m->active_screen == FPS_MENU_SCREEN_SHOP) { return fps_ui_menu_set_screen(m, FPS_MENU_SCREEN_NONE); }
        FpsMenuScreen target = (m->return_screen != FPS_MENU_SCREEN_NONE && m->return_screen != FPS_MENU_SCREEN_HELP && m->return_screen != FPS_MENU_SCREEN_SETTINGS && m->return_screen != FPS_MENU_SCREEN_SAVE_SLOTS && m->return_screen != FPS_MENU_SCREEN_SHOP) ? m->return_screen : FPS_MENU_SCREEN_PAUSE;
        return fps_ui_menu_set_screen_localized(m, target, m->texts);
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_menu_activate(FpsUiMenu *m, FpsMenuAction *out_action)
{
    if (m == NULL || out_action == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    *out_action = FPS_MENU_ACTION_NONE;
    if (m->active_screen == FPS_MENU_SCREEN_SETTINGS) {
        bool is_apply = false, is_back = false;
        EngineResult res = fps_ui_settings_view_activate(&m->settings_view, &is_apply, &is_back);
        if (is_back) {
            FpsMenuScreen target = (m->return_screen != FPS_MENU_SCREEN_NONE && m->return_screen != FPS_MENU_SCREEN_SETTINGS) ? m->return_screen : FPS_MENU_SCREEN_PAUSE;
            return fps_ui_menu_set_screen_localized(m, target, m->texts);
        }
        return res;
    }
    *out_action = (m->selected_index >= (int32_t)FPS_MENU_U32_ZERO && m->selected_index < (int32_t)m->item_count) ? m->items[m->selected_index].action : FPS_MENU_ACTION_NONE;
    return apply_menu_action(m, *out_action);
}

static bool hit_rect(float x, float y, const UiRect *r) { return (x >= r->x && x <= r->x + r->width && y >= r->y && y <= r->y + r->height); }

EngineResult fps_ui_menu_on_mouse_move(FpsUiMenu *m, float mx, float my)
{
    if (m == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    m->hovered_index = FPS_MENU_INDEX_NONE;
    for (uint32_t i = FPS_MENU_U32_ZERO; i < m->item_count; ++i) {
        if (hit_rect(mx, my, &m->items[i].rect)) {
            m->hovered_index = (int32_t)i;
            m->selected_index = (int32_t)i;
            break;
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_menu_on_mouse_down(FpsUiMenu *m, float mx, float my)
{
    if (m == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    EngineResult res = fps_ui_menu_on_mouse_move(m, mx, my);
    if (engine_result_is_error(res)) return res;
    m->is_mouse_pressed = (m->hovered_index != FPS_MENU_INDEX_NONE);
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_menu_on_mouse_up(FpsUiMenu *m, float mx, float my, FpsMenuAction *out_action)
{
    if (m == NULL || out_action == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    *out_action = FPS_MENU_ACTION_NONE;
    EngineResult res = fps_ui_menu_on_mouse_move(m, mx, my);
    if (engine_result_is_error(res)) return res;
    if (m->is_mouse_pressed && m->hovered_index != FPS_MENU_INDEX_NONE) *out_action = m->items[m->hovered_index].action;
    m->is_mouse_pressed = false;
    return apply_menu_action(m, *out_action);
}

EngineResult fps_ui_menu_build_widgets(const FpsUiMenu *m, UiWidgetTree *t, const FpsUiMenuDrawContext *ctx)
{
    if (m == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (m->active_screen == FPS_MENU_SCREEN_SETTINGS) {
        return fps_ui_settings_view_draw_build_widgets(&m->settings_view, t, ctx);
    }
    return fps_ui_menu_draw_build_widgets(m, t, ctx);
}
