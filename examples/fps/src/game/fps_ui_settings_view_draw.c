#include "game/fps_ui_settings_view_draw.h"
#include <stdio.h>
#include <string.h>
#include "core/core_defs.h"
#include "game/fps_control_bindings.h"
#include "game/fps_control_bindings_defs.h"
#include "game/fps_ui_settings_view_defs.h"
#include "game/fps_ui_theme.h"
#include "input/input_binding_prompt.h"

static EngineResult draw_panel(UiWidgetTree *t, UiRect r, Vec4 col, RhiTextureHandle tex)
{
    UiTransform tf = { .rect = r };
    uint32_t idx = UI_WIDGET_INVALID_INDEX;
    EngineResult res = ui_widget_tree_create_panel(t, UI_WIDGET_INVALID_INDEX, &tf, col, &idx);
    if (engine_result_is_ok(res) && idx != UI_WIDGET_INVALID_INDEX) {
        t->widgets[idx].texture = tex;
    }
    return res;
}

static EngineResult draw_text(
    UiWidgetTree *t, UiRect r, StringView text, const AssetFontAtlas *font,
    RhiTextureHandle tex, Vec4 col, UiTextAlign align, float target_size, float text_scale)
{
    if (font == NULL || text.length_bytes == SIZE_ZERO) return ENGINE_RESULT_OK;
    if (font->font_size <= FLOAT_ZERO) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    UiTransform tf = { .rect = r };
    uint32_t idx = UI_WIDGET_INVALID_INDEX;
    EngineResult res = ui_widget_tree_create_text_direct(t, UI_WIDGET_INVALID_INDEX, &tf, text, font, tex, col, align, &idx);
    if (engine_result_is_ok(res) && idx != UI_WIDGET_INVALID_INDEX) {
        float fsc = text_scale * (target_size / font->font_size);
        float text_width = FLOAT_ZERO;
        float text_height = FLOAT_ZERO;
        EngineResult measured = ui_text_shaper_measure(font, text, FLOAT_ZERO, &text_width, &text_height);
        if (measured != ENGINE_RESULT_OK) { return measured; }
        if (text_width * fsc > r.width && text_width > FLOAT_ZERO) { fsc = r.width / text_width; }
        if (text_height * fsc > r.height && text_height > FLOAT_ZERO) { fsc = r.height / text_height; }
        engine_result_ignore(ui_widget_tree_set_text_scale(t, idx, fsc));
    }
    return res;
}

static StringView localized_text(const FpsUiMenuDrawContext *context, const char *key)
{
    StringView text = string_view_from_cstr(FPS_CONTROLS_UNKNOWN);
    if (context->i18n != NULL && key != NULL) {
        engine_result_ignore(i18n_get_text_by_key(context->i18n, string_view_from_cstr(key), &text));
    }
    return text;
}

static void format_row_value(const FpsUiSettingsView *v, uint32_t r, char *buf, size_t cap, const FpsUiMenuDrawContext *context)
{
    if (v->active_tab == FPS_SETTINGS_TAB_GENERAL) {
        if (r == U32_ZERO) snprintf(buf, cap, FPS_SETTINGS_FMT_STRING, v->draft_settings.general.locale);
        else if (r == FPS_SETTINGS_ROW_1) snprintf(buf, cap, FPS_SETTINGS_FMT_SCALE, (double)v->draft_settings.general.text_scale);
        else if (r == FPS_SETTINGS_ROW_2) snprintf(buf, cap, FPS_SETTINGS_FMT_STRING, localized_text(context, v->draft_settings.general.show_fps ? FPS_SETTINGS_KEY_ON : FPS_SETTINGS_KEY_OFF).bytes);
    } else if (v->active_tab == FPS_SETTINGS_TAB_GRAPHICS) {
        if (r == U32_ZERO) snprintf(buf, cap, FPS_SETTINGS_FMT_RES, v->draft_settings.graphics.width, v->draft_settings.graphics.height);
        else if (r == FPS_SETTINGS_ROW_1) {
            uint32_t m = (uint32_t)v->draft_settings.graphics.display_mode;
            snprintf(buf, cap, FPS_SETTINGS_FMT_STRING, localized_text(context, m == PLATFORM_DISPLAY_WINDOWED ? FPS_SETTINGS_KEY_WINDOWED : (m == PLATFORM_DISPLAY_BORDERLESS ? FPS_SETTINGS_KEY_BORDERLESS : FPS_SETTINGS_KEY_FULLSCREEN)).bytes);
        } else if (r == FPS_SETTINGS_ROW_2) snprintf(buf, cap, FPS_SETTINGS_FMT_STRING, localized_text(context, v->draft_settings.graphics.vsync ? FPS_SETTINGS_KEY_ON : FPS_SETTINGS_KEY_OFF).bytes);
        else if (r == FPS_SETTINGS_ROW_3) snprintf(buf, cap, FPS_SETTINGS_FMT_FOV, (double)v->draft_settings.graphics.fov_degrees);
    } else if (v->active_tab == FPS_SETTINGS_TAB_AUDIO) {
        float val = (r == U32_ZERO) ? v->draft_settings.audio.master_volume : ((r == FPS_SETTINGS_ROW_1) ? v->draft_settings.audio.music_volume : ((r == FPS_SETTINGS_ROW_2) ? v->draft_settings.audio.sfx_volume : v->draft_settings.audio.ui_volume));
        snprintf(buf, cap, FPS_SETTINGS_FMT_PERCENT, (double)(val * FPS_SETTINGS_PERCENT_MULTIPLIER));
    }
}

static StringView row_label(const FpsUiMenuDrawContext *context, FpsSettingsTab tab, uint32_t row)
{
    static const char *const keys[FPS_SETTINGS_ROW_TAB_COUNT][FPS_SETTINGS_ROW_KEY_COUNT] = FPS_SETTINGS_ROW_KEYS;
    if ((uint32_t)tab >= FPS_SETTINGS_ROW_TAB_COUNT || row >= FPS_SETTINGS_ROW_KEY_COUNT) { return string_view_empty(); }
    return localized_text(context, keys[tab][row]);
}

static EngineResult draw_controls_row(
    const FpsUiSettingsView *v, UiWidgetTree *t, const FpsUiMenuDrawContext *ctx,
    uint32_t r, float ts, const AssetFontAtlas *font, RhiTextureHandle ftex)
{
    uint32_t act_idx = (v->controls_page * FPS_SETTINGS_VIEW_PAGE_SIZE) + r;
    if (act_idx >= fps_control_bindings_count()) return ENGINE_RESULT_OK;
    StringView act_name = fps_control_bindings_action_name(act_idx);
    StringView lbl = act_name, prompt = string_view_from_cstr(FPS_CONTROLS_UNKNOWN);
    if (ctx->i18n != NULL) engine_result_ignore(i18n_get_text_by_key(ctx->i18n, fps_control_bindings_label_key(act_idx), &lbl));
    if (ctx->action_map != NULL && ctx->i18n != NULL) engine_result_ignore(input_binding_prompt_get(ctx->action_map, ctx->i18n, act_name, &prompt));
    if (v->is_rebinding && r == v->selected_row) prompt = localized_text(ctx, FPS_SETTINGS_LOCALE_KEY_WAITING);

    UiRect lr = { v->row_rects[r].x + FPS_SETTINGS_ROW_TEXT_INSET, v->row_rects[r].y, v->row_rects[r].width * FPS_SETTINGS_COLUMN_LABEL, v->row_rects[r].height };
    UiRect vr = { v->row_rects[r].x + v->row_rects[r].width - (v->row_rects[r].width * FPS_SETTINGS_COLUMN_VALUE_WIDTH) - FPS_SETTINGS_ROW_TEXT_INSET, v->row_rects[r].y, v->row_rects[r].width * FPS_SETTINGS_COLUMN_VALUE_WIDTH, v->row_rects[r].height };
    FpsUiPalette fallback = (FpsUiPalette)FPS_PALETTE_DEFAULTS;
    const FpsUiPalette *palette = ctx->theme != NULL ? &ctx->theme->palette : &fallback;
    Vec4 pcol = (v->is_rebinding && r == v->selected_row) ? palette->accent : palette->teal;
    EngineResult res = draw_text(t, lr, lbl, font, ftex, palette->text, UI_TEXT_ALIGN_LEFT, FPS_SETTINGS_ROW_FONT_SIZE, ts);
    if (engine_result_is_ok(res)) res = draw_text(t, vr, prompt, font, ftex, pcol, UI_TEXT_ALIGN_RIGHT, FPS_SETTINGS_ROW_FONT_SIZE, ts);
    return res;
}

EngineResult fps_ui_settings_view_draw_build_widgets(const FpsUiSettingsView *v, UiWidgetTree *t, const FpsUiMenuDrawContext *ctx)
{
    if (v == NULL || t == NULL || ctx == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    float ts = v->draft_settings.general.text_scale > FLOAT_ZERO ? v->draft_settings.general.text_scale : FPS_MENU_F32_ONE;
    FpsUiPalette fallback = (FpsUiPalette)FPS_PALETTE_DEFAULTS;
    const FpsUiPalette *palette = ctx->theme != NULL ? &ctx->theme->palette : &fallback;
    const AssetFontAtlas *font = ctx->font_regular;
    RhiTextureHandle ftex = ctx->font_texture_regular, white = ctx->white_texture;

    engine_result_ignore(draw_panel(t, (UiRect){ FLOAT_ZERO, FLOAT_ZERO, v->canvas_width, v->canvas_height }, palette->background, white));
    engine_result_ignore(draw_panel(t, v->card_rect, palette->surface, white));

    engine_result_ignore(draw_text(t, v->title_rect, localized_text(ctx, FPS_SETTINGS_KEY_TITLE),
        font, ftex, palette->text, UI_TEXT_ALIGN_LEFT, FPS_SETTINGS_HEADER_FONT_SIZE, ts));
    static const char *const tab_names[FPS_SETTINGS_TAB_COUNT] = {
        FPS_SETTINGS_LOCALE_KEY_TAB_GENERAL, FPS_SETTINGS_LOCALE_KEY_TAB_GRAPHICS, FPS_SETTINGS_LOCALE_KEY_TAB_AUDIO, FPS_SETTINGS_LOCALE_KEY_TAB_CONTROLS
    };
    for (uint32_t i = U32_ZERO; i < FPS_SETTINGS_TAB_COUNT; i += U32_ONE) {
        Vec4 tc = (i == (uint32_t)v->active_tab) ? palette->raised : palette->surface;
        engine_result_ignore(draw_panel(t, v->tab_rects[i], tc, white));
        if (i == (uint32_t)v->active_tab) {
            UiRect underline = v->tab_rects[i];
            underline.y += underline.height - FPS_SETTINGS_ROW_GAP;
            underline.height = FPS_SETTINGS_ROW_GAP;
            engine_result_ignore(draw_panel(t, underline, palette->accent, white));
        }
        engine_result_ignore(draw_text(t, v->tab_rects[i], localized_text(ctx, tab_names[i]), font, ftex, palette->text, UI_TEXT_ALIGN_CENTER, FPS_SETTINGS_BUTTON_FONT_SIZE, ts));
    }

    for (uint32_t r = U32_ZERO; r < v->row_count && r < FPS_SETTINGS_VIEW_MAX_ROWS; r += U32_ONE) {
        Vec4 rc = (r == v->selected_row) ? palette->raised : palette->surface;
        engine_result_ignore(draw_panel(t, v->row_rects[r], rc, white));
        if (v->active_tab == FPS_SETTINGS_TAB_CONTROLS) {
            engine_result_ignore(draw_controls_row(v, t, ctx, r, ts, font, ftex));
        } else {
            char val_buf[FPS_SETTINGS_VALUE_CAPACITY] = {0};
            format_row_value(v, r, val_buf, sizeof(val_buf), ctx);
            UiRect lr = { v->row_rects[r].x + FPS_SETTINGS_ROW_TEXT_INSET, v->row_rects[r].y, v->row_rects[r].width * FPS_SETTINGS_COLUMN_LABEL, v->row_rects[r].height };
            UiRect vr = { v->row_rects[r].x + v->row_rects[r].width - (v->row_rects[r].width * FPS_SETTINGS_COLUMN_VALUE_WIDTH) - FPS_SETTINGS_ROW_TEXT_INSET, v->row_rects[r].y, v->row_rects[r].width * FPS_SETTINGS_COLUMN_VALUE_WIDTH, v->row_rects[r].height };
            engine_result_ignore(draw_text(t, lr, row_label(ctx, v->active_tab, r), font, ftex, palette->text, UI_TEXT_ALIGN_LEFT, FPS_SETTINGS_ROW_FONT_SIZE, ts));
            if ((v->active_tab == FPS_SETTINGS_TAB_AUDIO && r < FPS_SETTINGS_ROW_KEY_COUNT) || (v->active_tab == FPS_SETTINGS_TAB_GRAPHICS && r == FPS_SETTINGS_FOV_ROW)) {
                float values[] = {v->draft_settings.audio.master_volume, v->draft_settings.audio.music_volume,
                    v->draft_settings.audio.sfx_volume, v->draft_settings.audio.ui_volume};
                float fraction = v->active_tab == FPS_SETTINGS_TAB_AUDIO ? values[r] :
                    (v->draft_settings.graphics.fov_degrees - FPS_SETTINGS_MIN_FOV) / (FPS_SETTINGS_MAX_FOV - FPS_SETTINGS_MIN_FOV);
                UiRect track = {vr.x, vr.y + vr.height * FPS_SETTINGS_LAYOUT_HALF, vr.width * FPS_SETTINGS_SLIDER_SPAN, FPS_SETTINGS_SLIDER_HEIGHT};
                engine_result_ignore(draw_panel(t, track, palette->border, white));
                track.width *= fraction;
                engine_result_ignore(draw_panel(t, track, palette->teal, white));
                vr.x += vr.width * (FPS_MENU_F32_ONE - FPS_SETTINGS_SLIDER_TEXT_WIDTH);
                vr.width *= FPS_SETTINGS_SLIDER_TEXT_WIDTH;
            }
            engine_result_ignore(draw_text(t, vr, string_view_from_cstr(val_buf), font, ftex, palette->teal, UI_TEXT_ALIGN_RIGHT, FPS_SETTINGS_ROW_FONT_SIZE, ts));
        }
    }

    if (v->active_tab == FPS_SETTINGS_TAB_CONTROLS) {
        char page[FPS_SETTINGS_VALUE_CAPACITY] = CORE_ZERO_INIT;
        uint32_t pages = (fps_control_bindings_count() + FPS_SETTINGS_VIEW_PAGE_SIZE - U32_ONE) / FPS_SETTINGS_VIEW_PAGE_SIZE;
        snprintf(page, sizeof(page), FPS_SETTINGS_FMT_PAGE_COUNT, v->controls_page + U32_ONE, pages);
        engine_result_ignore(draw_text(t, v->title_rect, string_view_from_cstr(page), font, ftex, palette->muted,
            UI_TEXT_ALIGN_RIGHT, FPS_SETTINGS_STATUS_FONT_SIZE, ts));
    }
    StringView status = localized_text(ctx, v->is_dirty ? FPS_SETTINGS_KEY_UNSAVED : FPS_SETTINGS_KEY_SAVED);
    if (v->active_tab == FPS_SETTINGS_TAB_CONTROLS) { status = localized_text(ctx, FPS_SETTINGS_KEY_CONTROL_HINT); }
    engine_result_ignore(draw_text(t, v->status_rect, status, font, ftex, palette->muted,
        UI_TEXT_ALIGN_LEFT, FPS_SETTINGS_STATUS_FONT_SIZE, ts));
    Vec4 back_col = (v->selected_row == v->row_count) ? palette->raised : palette->surface;
    Vec4 apply_col = (v->selected_row == v->row_count + U32_ONE) ? palette->accent : palette->accent;
    engine_result_ignore(draw_panel(t, v->back_btn_rect, back_col, white));
    engine_result_ignore(draw_text(t, v->back_btn_rect, localized_text(ctx, FPS_SETTINGS_LOCALE_KEY_BACK), font, ftex, palette->text, UI_TEXT_ALIGN_CENTER, FPS_SETTINGS_BUTTON_FONT_SIZE, ts));
    engine_result_ignore(draw_panel(t, v->apply_btn_rect, apply_col, white));
    engine_result_ignore(draw_text(t, v->apply_btn_rect, localized_text(ctx, FPS_SETTINGS_LOCALE_KEY_APPLY), font, ftex, palette->text, UI_TEXT_ALIGN_CENTER, FPS_SETTINGS_BUTTON_FONT_SIZE, ts));
    return ENGINE_RESULT_OK;
}
