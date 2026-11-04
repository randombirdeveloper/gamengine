#include "game/fps_ui_menu.h"
#include <stdio.h>
#include <string.h>
#include "config/config_parser.h"
#include "config/config_store.h"
#include "core/core_defs.h"
#include "game/fps_hud_texts.h"
#include "input/input_binding_prompt.h"

EngineResult fps_ui_menu_prefs_default(FpsMenuPreferences *out_prefs)
{
    if (out_prefs == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    memset(out_prefs, (int)FPS_MENU_U32_ZERO, sizeof(*out_prefs));
    out_prefs->version = FPS_MENU_PREFS_VERSION;
    snprintf(out_prefs->locale, sizeof(out_prefs->locale), FPS_MENU_FMT_STR, FPS_MENU_DEFAULT_LOCALE);
    out_prefs->text_scale = FPS_MENU_DEFAULT_SCALE;
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_menu_prefs_load(FpsMenuPreferences *p, VfsContext *vfs, const char *uri, Allocator *scratch)
{
    if (p == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    engine_result_ignore(fps_ui_menu_prefs_default(p));
    if (vfs == NULL || scratch == NULL || uri == NULL) return ENGINE_RESULT_OK;
    ConfigStore *st = NULL;
    if (config_store_create(scratch, &st) != ENGINE_RESULT_OK) return ENGINE_RESULT_OK;
    if (config_parser_load_vfs(st, vfs, string_view_from_cstr(uri), scratch) != ENGINE_RESULT_OK) {
        engine_result_ignore(config_store_destroy(st));
        return ENGINE_RESULT_OK;
    }
    int64_t ver = (int64_t)FPS_MENU_U32_ZERO;
    EngineResult vres = config_store_get_int64(st, string_view_from_cstr(FPS_MENU_KEY_VERSION), &ver);
    if (vres == ENGINE_RESULT_OK && ver != (int64_t)FPS_MENU_PREFS_VERSION) {
        engine_result_ignore(config_store_destroy(st));
        return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    }
    if (vres == ENGINE_RESULT_OK) p->version = (uint32_t)ver;
    StringView lsv = {0};
    if (config_store_get_string(st, string_view_from_cstr(FPS_MENU_KEY_LOCALE), &lsv) == ENGINE_RESULT_OK && lsv.length_bytes > SIZE_ZERO && lsv.length_bytes < FPS_MENU_LOCALE_CAP) {
        if (string_view_equals(lsv, string_view_from_cstr(FPS_MENU_LOCALE_TR)) || string_view_equals(lsv, string_view_from_cstr(FPS_MENU_LOCALE_EN))) {
            memcpy(p->locale, lsv.bytes, lsv.length_bytes);
            p->locale[lsv.length_bytes] = FPS_MENU_CHAR_NULL;
        }
    }
    double sc = (double)FPS_MENU_F32_ZERO;
    if (config_store_get_float64(st, string_view_from_cstr(FPS_MENU_KEY_SCALE), &sc) == ENGINE_RESULT_OK && sc >= (double)FPS_MENU_SCALE_MIN && sc <= (double)FPS_MENU_SCALE_MAX) {
        p->text_scale = (float)sc;
    }
    bool mot = false;
    if (config_store_get_bool(st, string_view_from_cstr(FPS_MENU_KEY_MOTION), &mot) == ENGINE_RESULT_OK) p->reduced_motion = mot;
    engine_result_ignore(config_store_destroy(st));
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_menu_prefs_save(const FpsMenuPreferences *p, VfsContext *vfs, const char *uri)
{
    if (p == NULL || vfs == NULL || uri == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    char buf[FPS_MENU_PREFS_BUF_CAP] = {0};
    snprintf(buf, sizeof(buf), FPS_MENU_PREFS_FMT, (long long)p->version, p->locale, (double)p->text_scale, p->reduced_motion ? FPS_MENU_STR_TRUE : FPS_MENU_STR_FALSE);
    return vfs_context_write_atomic(vfs, string_view_from_cstr(uri), (ByteSpan){ (const uint8_t *)buf, strlen(buf) });
}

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
    if (s >= FPS_MENU_SCALE_MAX - (FPS_MENU_SCALE_STEP * FPS_MENU_F32_HALF)) return txt(t, FPS_HUD_MENU_SCALE_150, FPS_MENU_TEXT_SCALE_150);
    if (s >= FPS_MENU_SCALE_MID - (FPS_MENU_SCALE_STEP * FPS_MENU_F32_HALF)) return txt(t, FPS_HUD_MENU_SCALE_125, FPS_MENU_TEXT_SCALE_125);
    return txt(t, FPS_HUD_MENU_SCALE_100, FPS_MENU_TEXT_SCALE_100);
}

EngineResult fps_ui_menu_set_screen_localized(FpsUiMenu *m, FpsMenuScreen sc, const struct FpsHudTexts *texts)
{
    if (m == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    m->active_screen = sc;
    m->item_count = FPS_MENU_U32_ZERO;
    m->selected_index = FPS_MENU_INDEX_NONE;
    m->hovered_index = FPS_MENU_INDEX_NONE;
    m->is_mouse_pressed = false;
    bool is_tr = (strcmp(m->prefs.locale, FPS_MENU_LOCALE_TR) == (int)FPS_MENU_U32_ZERO);
    const char *lang_lbl = txt(texts, is_tr ? FPS_HUD_MENU_LANG_TR : FPS_HUD_MENU_LANG_EN, is_tr ? FPS_MENU_TEXT_LANG_TR : FPS_MENU_TEXT_LANG_EN);
    if (sc == FPS_MENU_SCREEN_PAUSE) {
        add_item(m, FPS_MENU_ITEM_RESUME, FPS_MENU_ACTION_RESUME, txt(texts, FPS_HUD_MENU_RESUME, FPS_MENU_TEXT_RESUME));
        add_item(m, FPS_MENU_ITEM_RESTART, FPS_MENU_ACTION_RESTART, txt(texts, FPS_HUD_MENU_RESTART, FPS_MENU_TEXT_RESTART));
        add_item(m, FPS_MENU_ITEM_LANGUAGE, FPS_MENU_ACTION_TOGGLE_LANGUAGE, lang_lbl);
        add_item(m, FPS_MENU_ITEM_TEXT_SCALE, FPS_MENU_ACTION_CYCLE_TEXT_SCALE, get_scale_label(texts, m->prefs.text_scale));
        add_item(m, FPS_MENU_ITEM_HELP, FPS_MENU_ACTION_OPEN_HELP, txt(texts, FPS_HUD_MENU_HELP, FPS_MENU_TEXT_HELP));
    } else if (sc == FPS_MENU_SCREEN_HELP) {
        add_item(m, FPS_MENU_ITEM_BACK, FPS_MENU_ACTION_BACK, txt(texts, FPS_HUD_MENU_BACK, FPS_MENU_TEXT_BACK));
    } else if (sc == FPS_MENU_SCREEN_GAME_OVER || sc == FPS_MENU_SCREEN_VICTORY) {
        add_item(m, FPS_MENU_ITEM_RESTART, FPS_MENU_ACTION_RESTART, txt(texts, FPS_HUD_MENU_RESTART, FPS_MENU_TEXT_RESTART));
        add_item(m, FPS_MENU_ITEM_LANGUAGE, FPS_MENU_ACTION_TOGGLE_LANGUAGE, lang_lbl);
    }
    if (m->item_count > FPS_MENU_U32_ZERO) m->selected_index = (int32_t)FPS_MENU_U32_ZERO;
    return fps_ui_menu_layout(m, m->canvas_width, m->canvas_height);
}

EngineResult fps_ui_menu_set_screen(FpsUiMenu *m, FpsMenuScreen sc) { return fps_ui_menu_set_screen_localized(m, sc, NULL); }

EngineResult fps_ui_menu_layout(FpsUiMenu *m, float w, float h)
{
    if (m == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    m->canvas_width = w;
    m->canvas_height = h;
    if (m->active_screen == FPS_MENU_SCREEN_NONE || w <= FPS_MENU_F32_ZERO || h <= FPS_MENU_F32_ZERO) return ENGINE_RESULT_OK;
    float sc = m->prefs.text_scale > FPS_MENU_F32_ZERO ? m->prefs.text_scale : FPS_MENU_DEFAULT_SCALE;
    float cw = (FPS_MENU_CARD_W * sc > w - FPS_MENU_CARD_PAD) ? (w - FPS_MENU_CARD_PAD) : (FPS_MENU_CARD_W * sc);
    float ch = (FPS_MENU_CARD_H * sc > h - FPS_MENU_CARD_PAD) ? (h - FPS_MENU_CARD_PAD) : (FPS_MENU_CARD_H * sc);
    float cx = (w - cw) * FPS_MENU_F32_HALF, cy = (h - ch) * FPS_MENU_F32_HALF;
    m->card_rect = (UiRect){ cx, cy, cw, ch };

    float bw = FPS_MENU_BTN_W * sc;
    if (bw > cw - (FPS_MENU_CARD_PAD * FPS_MENU_F32_TWO)) bw = cw - (FPS_MENU_CARD_PAD * FPS_MENU_F32_TWO);
    float bh = FPS_MENU_BTN_H * sc, bgap = FPS_MENU_BTN_GAP * sc;
    float bx = cx + (cw - bw) * FPS_MENU_F32_HALF;
    float by = (m->active_screen == FPS_MENU_SCREEN_HELP) ? (cy + ch - bh - (FPS_MENU_CARD_PAD * sc)) : (cy + (FPS_MENU_FIRST_BTN_Y * sc));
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

EngineResult fps_ui_menu_activate(FpsUiMenu *m, FpsMenuAction *out_action)
{
    if (m == NULL || out_action == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    *out_action = (m->selected_index >= (int32_t)FPS_MENU_U32_ZERO && m->selected_index < (int32_t)m->item_count) ? m->items[m->selected_index].action : FPS_MENU_ACTION_NONE;
    return ENGINE_RESULT_OK;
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
    engine_result_ignore(fps_ui_menu_on_mouse_move(m, mx, my));
    m->is_mouse_pressed = (m->hovered_index != FPS_MENU_INDEX_NONE);
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_menu_on_mouse_up(FpsUiMenu *m, float mx, float my, FpsMenuAction *out_action)
{
    if (m == NULL || out_action == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    *out_action = FPS_MENU_ACTION_NONE;
    engine_result_ignore(fps_ui_menu_on_mouse_move(m, mx, my));
    if (m->is_mouse_pressed && m->hovered_index != FPS_MENU_INDEX_NONE) *out_action = m->items[m->hovered_index].action;
    m->is_mouse_pressed = false;
    return ENGINE_RESULT_OK;
}

static void draw_help_table(const FpsUiMenu *m, UiWidgetTree *t, const FpsUiMenuDrawContext *ctx)
{
    static const char *const def_k[FPS_MENU_CTRL_ROW_COUNT] = {
        FPS_MENU_CTRL_KEY_MOVE, FPS_MENU_CTRL_KEY_FIRE, FPS_MENU_CTRL_KEY_RELOAD,
        FPS_MENU_CTRL_KEY_INTERACT, FPS_MENU_CTRL_KEY_PAUSE, FPS_MENU_CTRL_KEY_LANG
    };
    static const char *const act_names[FPS_MENU_CTRL_ROW_COUNT] = {
        FPS_MENU_ACT_NAME_MOVE, FPS_MENU_ACT_NAME_FIRE, FPS_MENU_ACT_NAME_RELOAD,
        FPS_MENU_ACT_NAME_INTERACT, FPS_MENU_ACT_NAME_PAUSE, FPS_MENU_ACT_NAME_LANG
    };
    static const FpsHudTextId act_ids[FPS_MENU_CTRL_ROW_COUNT] = {
        FPS_HUD_ACT_MOVE, FPS_HUD_ACT_FIRE, FPS_HUD_ACT_RELOAD,
        FPS_HUD_ACT_INTERACT, FPS_HUD_ACT_PAUSE, FPS_HUD_ACT_LANG
    };
    float sc = m->prefs.text_scale > FPS_MENU_F32_ZERO ? m->prefs.text_scale : FPS_MENU_DEFAULT_SCALE;
    float sy = m->card_rect.y + (FPS_MENU_CTRL_TABLE_Y * sc), rh = FPS_MENU_CTRL_ROW_H * sc;
    float kx = m->card_rect.x + (FPS_MENU_CARD_PAD * sc), ax = kx + (FPS_MENU_CTRL_COL_KEY_W * sc);
    for (uint32_t i = FPS_MENU_U32_ZERO; i < FPS_MENU_CTRL_ROW_COUNT; ++i) {
        float ry = sy + ((float)i * rh);
        StringView ksv = string_view_from_cstr(def_k[i]);
        if (ctx->action_map != NULL && ctx->i18n != NULL && i > FPS_MENU_U32_ZERO) {
            StringView psv = {0};
            if (input_binding_prompt_get(ctx->action_map, ctx->i18n, string_view_from_cstr(act_names[i]), &psv) == ENGINE_RESULT_OK && psv.length_bytes > SIZE_ZERO) {
                ksv = psv;
            }
        }
        StringView asv = string_view_from_cstr(txt(ctx->texts, act_ids[i], act_names[i]));
        UiTransform ktf = { .rect = (UiRect){ kx, ry, FPS_MENU_F32_ZERO, FPS_MENU_F32_ZERO } };
        engine_result_ignore(ui_widget_tree_create_text_direct(t, UI_WIDGET_INVALID_INDEX, &ktf, ksv, ctx->font_bold, ctx->font_texture_bold, FPS_MENU_COLOR_KEY_ACCENT, UI_TEXT_ALIGN_LEFT, NULL));
        UiTransform atf = { .rect = (UiRect){ ax, ry, FPS_MENU_F32_ZERO, FPS_MENU_F32_ZERO } };
        engine_result_ignore(ui_widget_tree_create_text_direct(t, UI_WIDGET_INVALID_INDEX, &atf, asv, ctx->font_regular, ctx->font_texture_regular, FPS_MENU_COLOR_TEXT_NORMAL, UI_TEXT_ALIGN_LEFT, NULL));
    }
}

EngineResult fps_ui_menu_build_widgets(const FpsUiMenu *m, UiWidgetTree *t, const FpsUiMenuDrawContext *ctx)
{
    if (m == NULL || t == NULL || ctx == NULL || m->active_screen == FPS_MENU_SCREEN_NONE) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    UiTransform btf = { .rect = (UiRect){ FPS_MENU_F32_ZERO, FPS_MENU_F32_ZERO, m->canvas_width, m->canvas_height } };
    uint32_t bidx = UI_WIDGET_INVALID_INDEX;
    engine_result_ignore(ui_widget_tree_create_panel(t, UI_WIDGET_INVALID_INDEX, &btf, FPS_MENU_COLOR_BACKDROP, &bidx));
    if (bidx != UI_WIDGET_INVALID_INDEX) t->widgets[bidx].texture = ctx->white_texture;

    UiTransform ctf = { .rect = m->card_rect };
    uint32_t cidx = UI_WIDGET_INVALID_INDEX;
    engine_result_ignore(ui_widget_tree_create_panel(t, UI_WIDGET_INVALID_INDEX, &ctf, FPS_MENU_COLOR_CARD_BG, &cidx));
    if (cidx != UI_WIDGET_INVALID_INDEX) t->widgets[cidx].texture = ctx->white_texture;

    const char *title = txt(ctx->texts, FPS_HUD_PAUSE_TITLE, FPS_MENU_TEXT_PAUSE);
    Vec4 tc = FPS_MENU_COLOR_TITLE;
    if (m->active_screen == FPS_MENU_SCREEN_HELP) title = txt(ctx->texts, FPS_HUD_MENU_HELP, FPS_MENU_CTRL_TITLE);
    else if (m->active_screen == FPS_MENU_SCREEN_GAME_OVER) { title = txt(ctx->texts, FPS_HUD_GAMEOVER_TITLE, FPS_MENU_TEXT_GAMEOVER); tc = FPS_MENU_COLOR_GAMEOVER; }
    else if (m->active_screen == FPS_MENU_SCREEN_VICTORY) { title = txt(ctx->texts, FPS_HUD_VICTORY_TITLE, FPS_MENU_TEXT_VICTORY); tc = FPS_MENU_COLOR_VICTORY; }

    float sc = m->prefs.text_scale > FPS_MENU_F32_ZERO ? m->prefs.text_scale : FPS_MENU_DEFAULT_SCALE;
    float tx = m->card_rect.x + (m->card_rect.width * FPS_MENU_F32_HALF), ty = m->card_rect.y + (FPS_MENU_TITLE_Y * sc);
    UiTransform ttf = { .rect = (UiRect){ tx, ty, FPS_MENU_F32_ZERO, FPS_MENU_F32_ZERO } };
    const AssetFontAtlas *tfont = ctx->font_bold != NULL ? ctx->font_bold : ctx->font_regular;
    RhiTextureHandle ttex = rhi_texture_handle_is_valid(ctx->font_texture_bold) ? ctx->font_texture_bold : ctx->font_texture_regular;
    if (tfont != NULL) engine_result_ignore(ui_widget_tree_create_text_direct(t, UI_WIDGET_INVALID_INDEX, &ttf, string_view_from_cstr(title), tfont, ttex, tc, UI_TEXT_ALIGN_CENTER, NULL));
    if ((m->active_screen == FPS_MENU_SCREEN_GAME_OVER || m->active_screen == FPS_MENU_SCREEN_VICTORY) && ctx->snapshot != NULL) {
        char sbuf[FPS_MENU_LABEL_CAP] = {0};
        snprintf(sbuf, sizeof(sbuf), FPS_MENU_FMT_STATS, ctx->snapshot->kill_count, ctx->snapshot->score);
        UiTransform stf = { .rect = (UiRect){ tx, m->card_rect.y + (FPS_MENU_SUBTITLE_Y * sc), FPS_MENU_F32_ZERO, FPS_MENU_F32_ZERO } };
        engine_result_ignore(ui_widget_tree_create_text_direct(t, UI_WIDGET_INVALID_INDEX, &stf, string_view_from_cstr(sbuf), ctx->font_regular, ctx->font_texture_regular, FPS_MENU_COLOR_SUBTITLE, UI_TEXT_ALIGN_CENTER, NULL));
    }
    if (m->active_screen == FPS_MENU_SCREEN_HELP) draw_help_table(m, t, ctx);

    for (uint32_t i = FPS_MENU_U32_ZERO; i < m->item_count; ++i) {
        const FpsUiMenuItem *it = &m->items[i];
        bool sel = (m->selected_index == (int32_t)i || m->hovered_index == (int32_t)i);
        Vec4 bc = (m->is_mouse_pressed && m->hovered_index == (int32_t)i) ? FPS_MENU_COLOR_BTN_PRESS : (sel ? FPS_MENU_COLOR_BTN_HOVER : FPS_MENU_COLOR_BTN_NORMAL);
        Vec4 xc = sel ? FPS_MENU_COLOR_TEXT_HOVER : FPS_MENU_COLOR_TEXT_NORMAL;
        UiTransform itf = { .rect = it->rect };
        uint32_t pidx = UI_WIDGET_INVALID_INDEX;
        engine_result_ignore(ui_widget_tree_create_panel(t, UI_WIDGET_INVALID_INDEX, &itf, bc, &pidx));
        if (pidx != UI_WIDGET_INVALID_INDEX) t->widgets[pidx].texture = ctx->white_texture;
        float ix = it->rect.x + (it->rect.width * FPS_MENU_F32_HALF);
        float iy = it->rect.y + (it->rect.height * FPS_MENU_F32_HALF) - ((FPS_MENU_TITLE_Y * FPS_MENU_F32_HALF) * sc);
        UiTransform xtf = { .rect = (UiRect){ ix, iy, FPS_MENU_F32_ZERO, FPS_MENU_F32_ZERO } };
        engine_result_ignore(ui_widget_tree_create_text_direct(t, UI_WIDGET_INVALID_INDEX, &xtf, string_view_from_cstr(it->label), tfont, ttex, xc, UI_TEXT_ALIGN_CENTER, NULL));
    }
    return ENGINE_RESULT_OK;
}
