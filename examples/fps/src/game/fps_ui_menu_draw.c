#include "game/fps_ui_menu_draw.h"
#include <stdio.h>
#include <string.h>
#include "core/core_defs.h"
#include "game/fps_control_bindings.h"
#include "game/fps_control_bindings_defs.h"
#include "game/fps_hud_texts.h"
#include "game/fps_ui_shop_view.h"
#include "game/fps_ui_frontend.h"
#include "game/fps_ui_shop_view_defs.h"
#include "input/input_binding_prompt.h"

static float compute_card_scale(const FpsUiMenu *m)
{
    if (m->active_screen == FPS_MENU_SCREEN_SHOP) {
        float horizontal = m->canvas_width / FPS_SHOP_VIEW_REFERENCE_WIDTH;
        float vertical = m->canvas_height / FPS_SHOP_VIEW_REFERENCE_HEIGHT;
        float scale = horizontal < vertical ? horizontal : vertical;
        return scale < FPS_SHOP_VIEW_MIN_SCALE ? FPS_SHOP_VIEW_MIN_SCALE : scale;
    }
    if (m->active_screen != FPS_MENU_SCREEN_HELP) {
        float horizontal = m->canvas_width / FPS_SHOP_VIEW_REFERENCE_WIDTH;
        float vertical = m->canvas_height / FPS_SHOP_VIEW_REFERENCE_HEIGHT;
        float scale = horizontal < vertical ? horizontal : vertical;
        return scale < FPS_SHOP_VIEW_MIN_SCALE ? FPS_SHOP_VIEW_MIN_SCALE : scale;
    }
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

static const char *txt(const FpsHudTexts *t, FpsHudTextId id, const char *def)
{
    const char *v = fps_hud_text(t, id);
    return v != NULL ? v : def;
}

EngineResult fps_ui_menu_draw_text(const FpsUiMenu *m, UiWidgetTree *t, const FpsUiMenuTextDesc *descriptor)
{
    if (m == NULL || t == NULL || descriptor == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    const AssetFontAtlas *font = descriptor->font;
    if (font == NULL) return ENGINE_RESULT_OK;
    UiRect box = descriptor->box;
    StringView text = descriptor->text;
    RhiTextureHandle tex = descriptor->texture;
    Vec4 color = descriptor->color;
    UiTextAlign align = descriptor->align;
    float target_fs = descriptor->target_size;
    float fsc = compute_menu_font_scale(m, font, target_fs);
    if (descriptor->shrink_to_fit) {
        float measured_width = FPS_MENU_F32_ZERO;
        float measured_height = FPS_MENU_F32_ZERO;
        EngineResult measured = ui_text_shaper_measure(font, text, FPS_MENU_F32_ZERO, &measured_width, &measured_height);
        if (measured != ENGINE_RESULT_OK) { return measured; }
        if (measured_width * fsc > box.width && measured_width > FPS_MENU_F32_ZERO) { fsc = box.width / measured_width; }
        if (measured_height * fsc > box.height && measured_height > FPS_MENU_F32_ZERO) { fsc = box.height / measured_height; }
    }
    StringView fitted = text;
    if (!descriptor->shrink_to_fit && box.width > FPS_MENU_F32_ZERO && fsc > FPS_MENU_F32_ZERO) {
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
    uint32_t count = fps_control_bindings_count();
    uint32_t page = (m->control_index / FPS_MENU_CTRL_PAGE_SIZE) * FPS_MENU_CTRL_PAGE_SIZE;
    float sc = compute_card_scale(m), sy = m->card_rect.y + (FPS_MENU_CTRL_EDIT_TABLE_Y * sc);
    float rh = FPS_MENU_CTRL_EDIT_ROW_H * sc, bh = FPS_MENU_CTRL_ROW_BOX_H * sc;
    float pad = FPS_MENU_CARD_PAD * sc, kw = FPS_MENU_CTRL_EDIT_KEY_W * sc, cgap = FPS_MENU_CTRL_COL_GAP * sc;
    float aw = m->card_rect.width - (pad * FPS_MENU_F32_TWO) - kw - cgap;
    const AssetFontAtlas *kfont = ctx->font_bold != NULL ? ctx->font_bold : ctx->font_regular;
    RhiTextureHandle ktex = rhi_texture_handle_is_valid(ctx->font_texture_bold) ? ctx->font_texture_bold : ctx->font_texture_regular;
    for (uint32_t row = FPS_MENU_U32_ZERO; row < FPS_MENU_CTRL_PAGE_SIZE && page + row < count; row += FPS_MENU_U32_ONE) {
        uint32_t index = page + row;
        StringView action = fps_control_bindings_action_name(index), label = action, prompt = string_view_from_cstr(FPS_CONTROLS_UNKNOWN);
        if (ctx->i18n != NULL) { engine_result_ignore(i18n_get_text_by_key(ctx->i18n, fps_control_bindings_label_key(index), &label)); }
        if (ctx->action_map != NULL && ctx->i18n != NULL) { engine_result_ignore(input_binding_prompt_get(ctx->action_map, ctx->i18n, action, &prompt)); }
        if (m->is_binding_capture && index == m->control_index) { prompt = string_view_from_cstr(FPS_MENU_CTRL_WAITING); }
        float kx = m->card_rect.x + pad, ax = kx + kw + cgap, ry = sy + ((float)row * rh);
        Vec4 action_color = index == m->control_index ? FPS_MENU_COLOR_TEXT_HOVER : FPS_MENU_COLOR_TEXT_NORMAL;
        EngineResult res = fps_ui_menu_draw_text(m, t, &(FpsUiMenuTextDesc){.box = (UiRect){ kx, ry, kw, bh }, .text = prompt, .font = kfont, .texture = ktex, .color = FPS_MENU_COLOR_KEY_ACCENT, .align = UI_TEXT_ALIGN_LEFT, .target_size = FPS_MENU_BODY_FONT_SIZE});
        if (engine_result_is_ok(res) && t->widget_count > FPS_MENU_U32_ZERO) t->widgets[t->widget_count - FPS_MENU_U32_ONE].is_binding_text = true;
        if (engine_result_is_ok(res)) res = fps_ui_menu_draw_text(m, t, &(FpsUiMenuTextDesc){.box = (UiRect){ ax, ry, aw, bh }, .text = label, .font = ctx->font_regular, .texture = ctx->font_texture_regular, .color = action_color, .align = UI_TEXT_ALIGN_LEFT, .target_size = FPS_MENU_BODY_FONT_SIZE});
        if (engine_result_is_error(res)) return res;
    }
    StringView hint = string_view_from_cstr(FPS_MENU_CTRL_HINT);
    if (ctx->i18n != NULL) { engine_result_ignore(i18n_get_text_by_key(ctx->i18n, string_view_from_cstr(FPS_MENU_CTRL_HINT_KEY), &hint)); }
    return fps_ui_menu_draw_text(m, t, &(FpsUiMenuTextDesc){.box = (UiRect){m->card_rect.x + pad, m->card_rect.y + (FPS_MENU_SUBTITLE_Y * sc), m->card_rect.width - pad * FPS_MENU_F32_TWO, bh}, .text = hint, .font = ctx->font_regular, .texture = ctx->font_texture_regular, .color = FPS_MENU_COLOR_SUBTITLE, .align = UI_TEXT_ALIGN_CENTER, .target_size = FPS_MENU_BODY_FONT_SIZE});
}

EngineResult fps_ui_menu_draw_panel(UiWidgetTree *t, UiRect box, Vec4 color, RhiTextureHandle tex)
{
    UiTransform tf = { .rect = box };
    uint32_t idx = UI_WIDGET_INVALID_INDEX;
    EngineResult res = ui_widget_tree_create_panel(t, UI_WIDGET_INVALID_INDEX, &tf, color, &idx);
    if (engine_result_is_ok(res)) t->widgets[idx].texture = tex;
    return res;
}

EngineResult fps_ui_menu_draw_build_widgets(const FpsUiMenu *m, UiWidgetTree *t, const FpsUiMenuDrawContext *ctx)
{
    if (m == NULL || t == NULL || ctx == NULL || m->active_screen == FPS_MENU_SCREEN_NONE) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (m->active_screen == FPS_MENU_SCREEN_SHOP) { return fps_ui_shop_view_build(m, t, ctx); }
    if (m->active_screen != FPS_MENU_SCREEN_HELP) { return fps_ui_frontend_build(m, t, ctx); }
    EngineResult res = ENGINE_RESULT_OK;
    if (m->active_screen == FPS_MENU_SCREEN_LANDING && rhi_texture_handle_is_valid(ctx->landing_bg_texture)) {
        res = fps_ui_menu_draw_panel(t, (UiRect){ FPS_MENU_F32_ZERO, FPS_MENU_F32_ZERO, m->canvas_width, m->canvas_height }, (Vec4){ FPS_MENU_F32_ONE, FPS_MENU_F32_ONE, FPS_MENU_F32_ONE, FPS_MENU_F32_ONE }, ctx->landing_bg_texture);
    } else {
        res = fps_ui_menu_draw_panel(t, (UiRect){ FPS_MENU_F32_ZERO, FPS_MENU_F32_ZERO, m->canvas_width, m->canvas_height }, FPS_MENU_COLOR_BACKDROP, ctx->white_texture);
    }
    if (engine_result_is_ok(res)) res = fps_ui_menu_draw_panel(t, m->card_rect, FPS_MENU_COLOR_CARD_BG, ctx->white_texture);
    if (engine_result_is_error(res)) return res;

    const struct FpsHudTexts *at = ctx->texts != NULL ? ctx->texts : m->texts;
    const char *title = txt(at, FPS_HUD_PAUSE_TITLE, FPS_MENU_TEXT_PAUSE);
    Vec4 tc = FPS_MENU_COLOR_TITLE;
    if (m->active_screen == FPS_MENU_SCREEN_HELP) title = txt(at, FPS_HUD_MENU_HELP, FPS_MENU_CTRL_TITLE);
    else if (m->active_screen == FPS_MENU_SCREEN_SHOP) title = txt(at, FPS_HUD_TEXT_COUNT, FPS_MENU_TEXT_SHOP);
    else if (m->active_screen == FPS_MENU_SCREEN_LANDING) {
        StringView localized_title = string_view_from_cstr(FPS_MENU_TEXT_LANDING);
        if (ctx->i18n != NULL) { engine_result_ignore(i18n_get_text_by_key(ctx->i18n, string_view_from_cstr(FPS_LANDING_KEY_TITLE), &localized_title)); }
        title = localized_title.bytes;
    }
    else if (m->active_screen == FPS_MENU_SCREEN_SAVE_SLOTS) { title = txt(at, FPS_HUD_LANDING_LOAD_GAME, FPS_MENU_TEXT_SAVE_SLOTS); }
    else if (m->active_screen == FPS_MENU_SCREEN_GAME_OVER) { title = txt(at, FPS_HUD_GAMEOVER_TITLE, FPS_MENU_TEXT_GAMEOVER); tc = FPS_MENU_COLOR_GAMEOVER; }
    else if (m->active_screen == FPS_MENU_SCREEN_VICTORY) { title = txt(at, FPS_HUD_VICTORY_TITLE, FPS_MENU_TEXT_VICTORY); tc = FPS_MENU_COLOR_VICTORY; }

    float sc = compute_card_scale(m), pad = FPS_MENU_CARD_PAD * sc, inner_w = m->card_rect.width - (pad * FPS_MENU_F32_TWO);
    UiRect title_box = { m->card_rect.x + pad, m->card_rect.y + (FPS_MENU_TITLE_Y * sc), inner_w, FPS_MENU_TITLE_H * sc };
    const AssetFontAtlas *tfont = ctx->font_bold != NULL ? ctx->font_bold : ctx->font_regular;
    RhiTextureHandle ttex = rhi_texture_handle_is_valid(ctx->font_texture_bold) ? ctx->font_texture_bold : ctx->font_texture_regular;
    res = fps_ui_menu_draw_text(m, t, &(FpsUiMenuTextDesc){.box = title_box, .text = string_view_from_cstr(title), .font = tfont, .texture = ttex, .color = tc, .align = UI_TEXT_ALIGN_CENTER, .target_size = FPS_MENU_TITLE_FONT_SIZE});
    if (engine_result_is_error(res)) return res;
    if ((m->active_screen == FPS_MENU_SCREEN_GAME_OVER || m->active_screen == FPS_MENU_SCREEN_VICTORY) && ctx->snapshot != NULL) {
        char sbuf[FPS_MENU_LABEL_CAP] = {0};
        snprintf(sbuf, sizeof(sbuf), FPS_MENU_FMT_STATS, ctx->snapshot->kill_count, ctx->snapshot->score);
        UiRect sub_box = { m->card_rect.x + pad, m->card_rect.y + (FPS_MENU_SUBTITLE_Y * sc), inner_w, FPS_MENU_SUBTITLE_H * sc };
        res = fps_ui_menu_draw_text(m, t, &(FpsUiMenuTextDesc){.box = sub_box, .text = string_view_from_cstr(sbuf), .font = ctx->font_regular, .texture = ctx->font_texture_regular, .color = FPS_MENU_COLOR_SUBTITLE, .align = UI_TEXT_ALIGN_CENTER, .target_size = FPS_MENU_BODY_FONT_SIZE});
        if (engine_result_is_error(res)) return res;
    }
    if (m->active_screen == FPS_MENU_SCREEN_SHOP && ctx->snapshot != NULL) {
        char sbuf[FPS_MENU_LABEL_CAP] = {0};
        snprintf(sbuf, sizeof(sbuf), FPS_MENU_FMT_SHOP_STATUS, ctx->snapshot->player.cash, ctx->snapshot->player.armor, ctx->snapshot->player.health);
        UiRect sub_box = { m->card_rect.x + pad, m->card_rect.y + (FPS_MENU_SUBTITLE_Y * sc), inner_w, FPS_MENU_SUBTITLE_H * sc };
        res = fps_ui_menu_draw_text(m, t, &(FpsUiMenuTextDesc){.box = sub_box, .text = string_view_from_cstr(sbuf), .font = ctx->font_regular, .texture = ctx->font_texture_regular, .color = FPS_MENU_COLOR_KEY_ACCENT, .align = UI_TEXT_ALIGN_CENTER, .target_size = FPS_MENU_BODY_FONT_SIZE});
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
        res = fps_ui_menu_draw_panel(t, it->rect, bc, ctx->white_texture);
        if (engine_result_is_error(res)) return res;
        float px = FPS_MENU_BTN_TEXT_PAD_X * sc, py = FPS_MENU_BTN_TEXT_PAD_Y * sc;
        UiRect btn_box = { it->rect.x + px, it->rect.y + py, it->rect.width - (px * FPS_MENU_F32_TWO), it->rect.height - (py * FPS_MENU_F32_TWO) };
        res = fps_ui_menu_draw_text(m, t, &(FpsUiMenuTextDesc){.box = btn_box, .text = string_view_from_cstr(it->label), .font = tfont, .texture = ttex, .color = xc, .align = UI_TEXT_ALIGN_CENTER, .target_size = FPS_MENU_BODY_FONT_SIZE});
        if (engine_result_is_error(res)) return res;
    }
    return ENGINE_RESULT_OK;
}
