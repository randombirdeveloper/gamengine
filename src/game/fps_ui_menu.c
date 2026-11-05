#include "game/fps_ui_menu.h"
#include <stdio.h>
#include <string.h>
#include "core/core_defs.h"
#include "game/fps_hud_texts.h"
#include "input/input_binding_prompt.h"

EngineResult fps_ui_menu_init(FpsUiMenu *m)
{
    if (m == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    memset(m, (int)FPS_MENU_U32_ZERO, sizeof(*m));
    m->selected_index = FPS_MENU_INDEX_NONE;
    m->hovered_index = FPS_MENU_INDEX_NONE;
    engine_result_ignore(fps_ui_menu_prefs_default(&m->prefs));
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

static const char *get_scale_label(const FpsHudTexts *t, float s)
{
    float h = FPS_MENU_SCALE_STEP * FPS_MENU_F32_HALF;
    if (s >= FPS_MENU_SCALE_MAX - h) return txt(t, FPS_HUD_MENU_SCALE_150, FPS_MENU_TEXT_SCALE_150);
    if (s >= FPS_MENU_SCALE_MID - h) return txt(t, FPS_HUD_MENU_SCALE_125, FPS_MENU_TEXT_SCALE_125);
    return txt(t, FPS_HUD_MENU_SCALE_100, FPS_MENU_TEXT_SCALE_100);
}

EngineResult fps_ui_menu_set_screen_localized(FpsUiMenu *m, FpsMenuScreen sc, const struct FpsHudTexts *texts)
{
    if (m == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (texts != NULL) m->texts = texts;
    const struct FpsHudTexts *at = texts != NULL ? texts : m->texts;
    if (sc != FPS_MENU_SCREEN_NONE && sc != FPS_MENU_SCREEN_HELP) m->return_screen = sc;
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
        add_item(m, FPS_MENU_ITEM_LANGUAGE, FPS_MENU_ACTION_TOGGLE_LANGUAGE, lang_lbl);
        add_item(m, FPS_MENU_ITEM_TEXT_SCALE, FPS_MENU_ACTION_CYCLE_TEXT_SCALE, get_scale_label(at, m->prefs.text_scale));
        add_item(m, FPS_MENU_ITEM_HELP, FPS_MENU_ACTION_OPEN_HELP, txt(at, FPS_HUD_MENU_HELP, FPS_MENU_TEXT_HELP));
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
    float ref_w = m->active_screen == FPS_MENU_SCREEN_HELP ? FPS_MENU_HELP_CARD_W : FPS_MENU_CARD_W;
    float sx = m->card_rect.width / ref_w, sy = m->card_rect.height / FPS_MENU_CARD_H;
    return sx < sy ? sx : sy;
}

static float compute_menu_font_scale(const FpsUiMenu *m, const AssetFontAtlas *font, float target_fs)
{
    float atlas_fs = (font != NULL && font->font_size > FPS_MENU_F32_ZERO) ? font->font_size : FPS_MENU_BASE_FONT_SIZE;
    return compute_card_scale(m) * (target_fs / atlas_fs);
}

EngineResult fps_ui_menu_layout(FpsUiMenu *m, float w, float h)
{
    if (m == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    m->canvas_width = w;
    m->canvas_height = h;
    if (m->active_screen == FPS_MENU_SCREEN_NONE || w <= FPS_MENU_F32_ZERO || h <= FPS_MENU_F32_ZERO) return ENGINE_RESULT_OK;
    float raw_sc = m->prefs.text_scale > FPS_MENU_F32_ZERO ? m->prefs.text_scale : FPS_MENU_DEFAULT_SCALE;
    float ref_w = m->active_screen == FPS_MENU_SCREEN_HELP ? FPS_MENU_HELP_CARD_W : FPS_MENU_CARD_W;
    float cw = (ref_w * raw_sc > w - FPS_MENU_CARD_PAD) ? (w - FPS_MENU_CARD_PAD) : (ref_w * raw_sc);
    float ch = (FPS_MENU_CARD_H * raw_sc > h - FPS_MENU_CARD_PAD) ? (h - FPS_MENU_CARD_PAD) : (FPS_MENU_CARD_H * raw_sc);
    float cx = (w - cw) * FPS_MENU_F32_HALF, cy = (h - ch) * FPS_MENU_F32_HALF;
    m->card_rect = (UiRect){ cx, cy, cw, ch };
    float sc = compute_card_scale(m);
    float bw = FPS_MENU_BTN_W * sc, max_bw = cw - (FPS_MENU_CARD_PAD * FPS_MENU_F32_TWO * sc);
    if (bw > max_bw) bw = max_bw;
    float bh = FPS_MENU_BTN_H * sc, bgap = FPS_MENU_BTN_GAP * sc, bx = cx + (cw - bw) * FPS_MENU_F32_HALF;
    float first_y = (m->active_screen == FPS_MENU_SCREEN_GAME_OVER || m->active_screen == FPS_MENU_SCREEN_VICTORY) ? FPS_MENU_END_FIRST_BTN_Y : FPS_MENU_FIRST_BTN_Y;
    float by = (m->active_screen == FPS_MENU_SCREEN_HELP) ? (cy + ch - bh - (FPS_MENU_CARD_PAD * sc)) : (cy + (first_y * sc));
    for (uint32_t i = FPS_MENU_U32_ZERO; i < m->item_count; ++i) {
        m->items[i].rect = (UiRect){ bx, by + ((float)i * (bh + bgap)), bw, bh };
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_menu_nav_up(FpsUiMenu *m)
{
    if (m == NULL || m->item_count == FPS_MENU_U32_ZERO) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    m->selected_index = (m->selected_index <= (int32_t)FPS_MENU_U32_ZERO) ? (int32_t)(m->item_count - FPS_MENU_U32_ONE) : (m->selected_index - (int32_t)FPS_MENU_U32_ONE);
    m->hovered_index = m->selected_index;
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_menu_nav_down(FpsUiMenu *m)
{
    if (m == NULL || m->item_count == FPS_MENU_U32_ZERO) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    m->selected_index = (m->selected_index >= (int32_t)(m->item_count - FPS_MENU_U32_ONE)) ? (int32_t)FPS_MENU_U32_ZERO : (m->selected_index + (int32_t)FPS_MENU_U32_ONE);
    m->hovered_index = m->selected_index;
    return ENGINE_RESULT_OK;
}

static EngineResult rebuild_keeping_selection(FpsUiMenu *m)
{
    int32_t sel = m->selected_index, hov = m->hovered_index;
    EngineResult res = fps_ui_menu_set_screen_localized(m, m->active_screen, m->texts);
    m->selected_index = sel;
    m->hovered_index = hov;
    return res;
}

static EngineResult apply_menu_action(FpsUiMenu *m, FpsMenuAction act)
{
    if (act == FPS_MENU_ACTION_OPEN_HELP) return fps_ui_menu_set_screen_localized(m, FPS_MENU_SCREEN_HELP, m->texts);
    if (act == FPS_MENU_ACTION_BACK) {
        FpsMenuScreen target = (m->return_screen != FPS_MENU_SCREEN_NONE && m->return_screen != FPS_MENU_SCREEN_HELP) ? m->return_screen : FPS_MENU_SCREEN_PAUSE;
        return fps_ui_menu_set_screen_localized(m, target, m->texts);
    }
    if (act == FPS_MENU_ACTION_CYCLE_TEXT_SCALE) {
        float half_step = FPS_MENU_SCALE_STEP * FPS_MENU_F32_HALF;
        m->prefs.text_scale = (m->prefs.text_scale < FPS_MENU_SCALE_MID - half_step) ? FPS_MENU_SCALE_MID : ((m->prefs.text_scale < FPS_MENU_SCALE_MAX - half_step) ? FPS_MENU_SCALE_MAX : FPS_MENU_SCALE_MIN);
        return rebuild_keeping_selection(m);
    }
    if (act == FPS_MENU_ACTION_TOGGLE_LANGUAGE) {
        bool is_tr = (strcmp(m->prefs.locale, FPS_MENU_LOCALE_TR) == (int)FPS_MENU_U32_ZERO);
        snprintf(m->prefs.locale, sizeof(m->prefs.locale), FPS_MENU_FMT_STR, is_tr ? FPS_MENU_LOCALE_EN : FPS_MENU_LOCALE_TR);
        return rebuild_keeping_selection(m);
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_menu_activate(FpsUiMenu *m, FpsMenuAction *out_action)
{
    if (m == NULL || out_action == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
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

static EngineResult add_menu_text(
    const FpsUiMenu *m, UiWidgetTree *t, UiRect box, StringView text,
    const AssetFontAtlas *font, RhiTextureHandle tex, Vec4 color, UiTextAlign align, float target_fs)
{
    if (font == NULL) return ENGINE_RESULT_OK;
    float fsc = compute_menu_font_scale(m, font, target_fs);
    StringView fitted = text;
    if (box.width > FPS_MENU_F32_ZERO && fsc > FPS_MENU_F32_ZERO) {
        EngineResult fres = ui_text_shaper_fit_single_line(font, NULL, text, box.width / fsc, &fitted);
        if (engine_result_is_error(fres)) return fres;
    }
    UiTransform tf = { .rect = box };
    uint32_t idx = UI_WIDGET_INVALID_INDEX;
    EngineResult res = ui_widget_tree_create_text_direct(t, UI_WIDGET_INVALID_INDEX, &tf, fitted, font, tex, color, align, &idx);
    return engine_result_is_ok(res) ? ui_widget_tree_set_text_scale(t, idx, fsc) : res;
}

static EngineResult draw_help_table(const FpsUiMenu *m, UiWidgetTree *t, const FpsUiMenuDrawContext *ctx)
{
    static const char *const def_k[FPS_MENU_CTRL_ROW_COUNT] = { FPS_MENU_CTRL_KEY_MOVE, FPS_MENU_CTRL_KEY_LOOK, FPS_MENU_CTRL_KEY_SPRINT, FPS_MENU_CTRL_KEY_JUMP, FPS_MENU_CTRL_KEY_FIRE, FPS_MENU_CTRL_KEY_RELOAD, FPS_MENU_CTRL_KEY_INTERACT, FPS_MENU_CTRL_KEY_CROUCH, FPS_MENU_CTRL_KEY_PRONE, FPS_MENU_CTRL_KEY_WEAPONS, FPS_MENU_CTRL_KEY_GRENADE, FPS_MENU_CTRL_KEY_FLASH, FPS_MENU_CTRL_KEY_TRICK, FPS_MENU_CTRL_KEY_PAUSE, FPS_MENU_CTRL_KEY_LANG, FPS_MENU_CTRL_KEY_RESTART, FPS_MENU_CTRL_KEY_NAV, FPS_MENU_CTRL_KEY_SELECT };
    static const char *const act_names[FPS_MENU_CTRL_ROW_COUNT] = { FPS_MENU_ACT_NAME_MOVE, FPS_MENU_ACT_NAME_NONE, FPS_MENU_ACT_NAME_SPRINT, FPS_MENU_ACT_NAME_JUMP, FPS_MENU_ACT_NAME_FIRE, FPS_MENU_ACT_NAME_RELOAD, FPS_MENU_ACT_NAME_INTERACT, FPS_MENU_ACT_NAME_CROUCH, FPS_MENU_ACT_NAME_PRONE, FPS_MENU_ACT_NAME_NONE, FPS_MENU_ACT_NAME_GRENADE, FPS_MENU_ACT_NAME_FLASH, FPS_MENU_ACT_NAME_TRICK, FPS_MENU_ACT_NAME_PAUSE, FPS_MENU_ACT_NAME_LANG, FPS_MENU_ACT_NAME_RESTART, FPS_MENU_ACT_NAME_NONE, FPS_MENU_ACT_NAME_NONE };
    static const FpsHudTextId act_ids[FPS_MENU_CTRL_ROW_COUNT] = { FPS_HUD_ACT_MOVE, FPS_HUD_ACT_LOOK, FPS_HUD_ACT_SPRINT, FPS_HUD_ACT_JUMP, FPS_HUD_ACT_FIRE, FPS_HUD_ACT_RELOAD, FPS_HUD_ACT_INTERACT, FPS_HUD_ACT_CROUCH, FPS_HUD_ACT_PRONE, FPS_HUD_ACT_WEAPONS, FPS_HUD_ACT_GRENADE, FPS_HUD_ACT_FLASH, FPS_HUD_ACT_TRICK, FPS_HUD_ACT_PAUSE, FPS_HUD_ACT_LANG, FPS_HUD_ACT_RESTART, FPS_HUD_ACT_MENU_NAV, FPS_HUD_ACT_MENU_SELECT };
    float sc = compute_card_scale(m), sy = m->card_rect.y + (FPS_MENU_CTRL_TABLE_Y * sc), rh = FPS_MENU_CTRL_ROW_H * sc, bh = FPS_MENU_CTRL_ROW_BOX_H * sc;
    float pad = FPS_MENU_CARD_PAD * sc, kw = FPS_MENU_CTRL_COL_KEY_W * sc, cgap = FPS_MENU_CTRL_COL_GAP * sc, column_gap = FPS_MENU_CTRL_COLUMN_GAP * sc;
    float column_w = (m->card_rect.width - (pad * FPS_MENU_F32_TWO) - column_gap) / (float)FPS_MENU_CTRL_COLUMN_COUNT;
    const AssetFontAtlas *kfont = ctx->font_bold != NULL ? ctx->font_bold : ctx->font_regular;
    RhiTextureHandle ktex = rhi_texture_handle_is_valid(ctx->font_texture_bold) ? ctx->font_texture_bold : ctx->font_texture_regular;
    for (uint32_t i = FPS_MENU_U32_ZERO; i < FPS_MENU_CTRL_ROW_COUNT; ++i) {
        uint32_t column = i / FPS_MENU_CTRL_ROWS_PER_COLUMN, row = i % FPS_MENU_CTRL_ROWS_PER_COLUMN;
        float kx = m->card_rect.x + pad + ((float)column * (column_w + column_gap));
        float ax = kx + kw + cgap, aw = column_w - kw - cgap, ry = sy + ((float)row * rh);
        StringView ksv = string_view_from_cstr(def_k[i]), psv = {0};
        if (ctx->action_map != NULL && ctx->i18n != NULL && input_binding_prompt_get(ctx->action_map, ctx->i18n, string_view_from_cstr(act_names[i]), &psv) == ENGINE_RESULT_OK && psv.length_bytes > SIZE_ZERO) ksv = psv;
        StringView asv = string_view_from_cstr(txt(ctx->texts, act_ids[i], act_names[i]));
        EngineResult res = add_menu_text(m, t, (UiRect){ kx, ry, kw, bh }, ksv, kfont, ktex, FPS_MENU_COLOR_KEY_ACCENT, UI_TEXT_ALIGN_LEFT, FPS_MENU_BODY_FONT_SIZE);
        if (engine_result_is_ok(res) && t->widget_count > FPS_MENU_U32_ZERO) t->widgets[t->widget_count - FPS_MENU_U32_ONE].is_binding_text = true;
        if (engine_result_is_ok(res)) res = add_menu_text(m, t, (UiRect){ ax, ry, aw, bh }, asv, ctx->font_regular, ctx->font_texture_regular, FPS_MENU_COLOR_TEXT_NORMAL, UI_TEXT_ALIGN_LEFT, FPS_MENU_BODY_FONT_SIZE);
        if (engine_result_is_error(res)) return res;
    }
    return ENGINE_RESULT_OK;
}

static EngineResult add_menu_panel(UiWidgetTree *t, UiRect box, Vec4 color, RhiTextureHandle tex)
{
    UiTransform tf = { .rect = box };
    uint32_t idx = UI_WIDGET_INVALID_INDEX;
    EngineResult res = ui_widget_tree_create_panel(t, UI_WIDGET_INVALID_INDEX, &tf, color, &idx);
    if (engine_result_is_ok(res)) t->widgets[idx].texture = tex;
    return res;
}

EngineResult fps_ui_menu_build_widgets(const FpsUiMenu *m, UiWidgetTree *t, const FpsUiMenuDrawContext *ctx)
{
    if (m == NULL || t == NULL || ctx == NULL || m->active_screen == FPS_MENU_SCREEN_NONE) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    EngineResult res = add_menu_panel(t, (UiRect){ FPS_MENU_F32_ZERO, FPS_MENU_F32_ZERO, m->canvas_width, m->canvas_height }, FPS_MENU_COLOR_BACKDROP, ctx->white_texture);
    if (engine_result_is_ok(res)) res = add_menu_panel(t, m->card_rect, FPS_MENU_COLOR_CARD_BG, ctx->white_texture);
    if (engine_result_is_error(res)) return res;

    const struct FpsHudTexts *at = ctx->texts != NULL ? ctx->texts : m->texts;
    const char *title = txt(at, FPS_HUD_PAUSE_TITLE, FPS_MENU_TEXT_PAUSE);
    Vec4 tc = FPS_MENU_COLOR_TITLE;
    if (m->active_screen == FPS_MENU_SCREEN_HELP) title = txt(at, FPS_HUD_MENU_HELP, FPS_MENU_CTRL_TITLE);
    else if (m->active_screen == FPS_MENU_SCREEN_GAME_OVER) { title = txt(at, FPS_HUD_GAMEOVER_TITLE, FPS_MENU_TEXT_GAMEOVER); tc = FPS_MENU_COLOR_GAMEOVER; }
    else if (m->active_screen == FPS_MENU_SCREEN_VICTORY) { title = txt(at, FPS_HUD_VICTORY_TITLE, FPS_MENU_TEXT_VICTORY); tc = FPS_MENU_COLOR_VICTORY; }

    float sc = compute_card_scale(m), pad = FPS_MENU_CARD_PAD * sc, inner_w = m->card_rect.width - (pad * FPS_MENU_F32_TWO);
    UiRect title_box = { m->card_rect.x + pad, m->card_rect.y + (FPS_MENU_TITLE_Y * sc), inner_w, FPS_MENU_TITLE_H * sc };
    const AssetFontAtlas *tfont = ctx->font_bold != NULL ? ctx->font_bold : ctx->font_regular;
    RhiTextureHandle ttex = rhi_texture_handle_is_valid(ctx->font_texture_bold) ? ctx->font_texture_bold : ctx->font_texture_regular;
    res = add_menu_text(m, t, title_box, string_view_from_cstr(title), tfont, ttex, tc, UI_TEXT_ALIGN_CENTER, FPS_MENU_TITLE_FONT_SIZE);
    if (engine_result_is_error(res)) return res;
    if ((m->active_screen == FPS_MENU_SCREEN_GAME_OVER || m->active_screen == FPS_MENU_SCREEN_VICTORY) && ctx->snapshot != NULL) {
        char sbuf[FPS_MENU_LABEL_CAP] = {0};
        snprintf(sbuf, sizeof(sbuf), FPS_MENU_FMT_STATS, ctx->snapshot->kill_count, ctx->snapshot->score);
        UiRect sub_box = { m->card_rect.x + pad, m->card_rect.y + (FPS_MENU_SUBTITLE_Y * sc), inner_w, FPS_MENU_SUBTITLE_H * sc };
        res = add_menu_text(m, t, sub_box, string_view_from_cstr(sbuf), ctx->font_regular, ctx->font_texture_regular, FPS_MENU_COLOR_SUBTITLE, UI_TEXT_ALIGN_CENTER, FPS_MENU_BODY_FONT_SIZE);
        if (engine_result_is_error(res)) return res;
    }
    if (m->active_screen == FPS_MENU_SCREEN_HELP) {
        res = draw_help_table(m, t, ctx);
        if (engine_result_is_error(res)) return res;
    }
    for (uint32_t i = FPS_MENU_U32_ZERO; i < m->item_count; ++i) {
        const FpsUiMenuItem *it = &m->items[i];
        bool sel = (m->selected_index == (int32_t)i || m->hovered_index == (int32_t)i);
        Vec4 bc = (m->is_mouse_pressed && m->hovered_index == (int32_t)i) ? FPS_MENU_COLOR_BTN_PRESS : (sel ? FPS_MENU_COLOR_BTN_HOVER : FPS_MENU_COLOR_BTN_NORMAL);
        Vec4 xc = sel ? FPS_MENU_COLOR_TEXT_HOVER : FPS_MENU_COLOR_TEXT_NORMAL;
        res = add_menu_panel(t, it->rect, bc, ctx->white_texture);
        if (engine_result_is_error(res)) return res;
        float px = FPS_MENU_BTN_TEXT_PAD_X * sc, py = FPS_MENU_BTN_TEXT_PAD_Y * sc;
        UiRect btn_box = { it->rect.x + px, it->rect.y + py, it->rect.width - (px * FPS_MENU_F32_TWO), it->rect.height - (py * FPS_MENU_F32_TWO) };
        res = add_menu_text(m, t, btn_box, string_view_from_cstr(it->label), tfont, ttex, xc, UI_TEXT_ALIGN_CENTER, FPS_MENU_BODY_FONT_SIZE);
        if (engine_result_is_error(res)) return res;
    }
    return ENGINE_RESULT_OK;
}
