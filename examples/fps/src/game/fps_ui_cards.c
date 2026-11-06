#include "game/fps_ui_cards.h"
#include <stdio.h>
#include "core/core_defs.h"
#include "game/fps_ui_renderer.h"

static EngineResult draw_panel(FpsUiRenderer *r, float x, float y, float w, float h, Vec4 col)
{
    return fps_ui_renderer_add_panel(r, x, y, w, h, col, NULL);
}

static EngineResult draw_skull(FpsUiRenderer *r, float x, float y, float s, Vec4 col)
{
    EngineResult res = draw_panel(r, x + (s * 0.15f), y + (s * 0.10f), s * 0.70f, s * 0.48f, col);
    if (engine_result_is_ok(res)) res = draw_panel(r, x + (s * 0.28f), y + (s * 0.58f), s * 0.44f, s * 0.32f, col);
    return res;
}

static EngineResult draw_star(FpsUiRenderer *r, float x, float y, float s, Vec4 col)
{
    EngineResult res = draw_panel(r, x + (s * 0.25f), y + (s * 0.25f), s * 0.50f, s * 0.50f, col);
    if (engine_result_is_ok(res)) res = draw_panel(r, x + (s * 0.38f), y + (s * 0.08f), s * 0.24f, s * 0.84f, col);
    return res;
}

static EngineResult draw_coin(FpsUiRenderer *r, float x, float y, float s, Vec4 col)
{
    Vec4 hi = FPS_UI_CARD_COLOR_GOLD_BRIGHT;
    EngineResult res = draw_panel(r, x + (s * 0.12f), y + (s * 0.12f), s * 0.76f, s * 0.76f, col);
    if (engine_result_is_ok(res)) res = draw_panel(r, x + (s * 0.44f), y + (s * 0.24f), s * 0.12f, s * 0.52f, hi);
    return res;
}

static EngineResult draw_armor(FpsUiRenderer *r, float x, float y, float s, Vec4 col)
{
    EngineResult res = draw_panel(r, x + (s * 0.15f), y + (s * 0.15f), s * 0.70f, s * 0.48f, col);
    if (engine_result_is_ok(res)) res = draw_panel(r, x + (s * 0.28f), y + (s * 0.63f), s * 0.44f, s * 0.25f, col);
    return res;
}

static EngineResult draw_health(FpsUiRenderer *r, float x, float y, float s, Vec4 col)
{
    EngineResult res = draw_panel(r, x + (s * 0.38f), y + (s * 0.12f), s * 0.24f, s * 0.76f, col);
    if (engine_result_is_ok(res)) res = draw_panel(r, x + (s * 0.12f), y + (s * 0.38f), s * 0.76f, s * 0.24f, col);
    return res;
}

static EngineResult draw_clock(FpsUiRenderer *r, float x, float y, float s, Vec4 col)
{
    Vec4 hand = FPS_UI_CARD_COLOR_TEXT_VALUE;
    EngineResult res = draw_panel(r, x + (s * 0.12f), y + (s * 0.12f), s * 0.76f, s * 0.76f, col);
    if (engine_result_is_ok(res)) res = draw_panel(r, x + (s * 0.44f), y + (s * 0.26f), s * 0.12f, s * 0.30f, hand);
    return res;
}

EngineResult fps_ui_cards_draw_icon(FpsUiRenderer *r, FpsUiIconType icon, float x, float y, float size, Vec4 color)
{
    if (r == NULL || size <= FPS_UI_CARD_F32_ZERO) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    switch (icon) {
        case FPS_UI_ICON_SKULL: return draw_skull(r, x, y, size, color);
        case FPS_UI_ICON_STAR: return draw_star(r, x, y, size, color);
        case FPS_UI_ICON_COIN: return draw_coin(r, x, y, size, color);
        case FPS_UI_ICON_ARMOR: return draw_armor(r, x, y, size, color);
        case FPS_UI_ICON_HEALTH: return draw_health(r, x, y, size, color);
        case FPS_UI_ICON_CLOCK: return draw_clock(r, x, y, size, color);
        default: return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
}

EngineResult fps_ui_cards_draw_frame(FpsUiRenderer *r, UiRect rect, Vec4 bg_col, Vec4 border_col, Vec4 accent_col, float border_w, float accent_w)
{
    if (r == NULL || rect.width <= FPS_UI_CARD_F32_ZERO || rect.height <= FPS_UI_CARD_F32_ZERO) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    EngineResult res = draw_panel(r, rect.x, rect.y, rect.width, rect.height, bg_col);
    if (engine_result_is_ok(res)) res = draw_panel(r, rect.x, rect.y, accent_w, rect.height, accent_col);
    if (engine_result_is_ok(res) && border_w > FPS_UI_CARD_F32_ZERO) {
        res = draw_panel(r, rect.x + accent_w, rect.y, rect.width - accent_w, border_w, border_col);
    }
    return res;
}

EngineResult fps_ui_cards_draw_stat(
    FpsUiRenderer *r, UiRect rect, FpsUiIconType icon, StringView title, StringView value,
    Vec4 accent_col, const AssetFontAtlas *font, RhiTextureHandle font_tex)
{
    if (r == NULL || rect.width <= FPS_UI_CARD_F32_ZERO || rect.height <= FPS_UI_CARD_F32_ZERO) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    float bw = FPS_UI_CARD_BORDER_THICK, aw = FPS_UI_CARD_ACCENT_BAR_W;
    EngineResult res = fps_ui_cards_draw_frame(r, rect, FPS_UI_CARD_COLOR_BG, FPS_UI_CARD_COLOR_BORDER, accent_col, bw, aw);
    if (engine_result_is_error(res)) return res;

    float isize = rect.height * 0.58f;
    if (isize > FPS_UI_CARD_ICON_SIZE) isize = FPS_UI_CARD_ICON_SIZE;
    float ix = rect.x + aw + FPS_UI_CARD_ICON_PAD;
    float iy = rect.y + ((rect.height - isize) * FPS_UI_CARD_F32_HALF);
    res = fps_ui_cards_draw_icon(r, icon, ix, iy, isize, accent_col);
    if (engine_result_is_error(res) || font == NULL) return res;

    float tx = ix + isize + FPS_UI_CARD_ICON_PAD;
    float tw = rect.x + rect.width - tx - FPS_UI_CARD_ICON_PAD;
    if (tw <= FPS_UI_CARD_F32_ZERO) return ENGINE_RESULT_OK;

    if (title.length_bytes > (size_t)FPS_UI_CARD_U32_ZERO) {
        char buf[FPS_UI_CARD_BUF_SIZE * FPS_UI_CARD_U32_TWO] = {0};
        snprintf(buf, sizeof(buf), "%.*s: %.*s", (int)title.length_bytes, title.bytes, (int)value.length_bytes, value.bytes);
        UiRect vr = { tx, rect.y, tw, rect.height };
        return fps_ui_renderer_add_text_box(r, vr, string_view_from_cstr(buf), font, font_tex, FPS_UI_CARD_COLOR_TEXT_VALUE, UI_TEXT_ALIGN_LEFT, true, NULL);
    }
    UiRect vr = { tx, rect.y, tw, rect.height };
    return fps_ui_renderer_add_text_box(r, vr, value, font, font_tex, FPS_UI_CARD_COLOR_TEXT_VALUE, UI_TEXT_ALIGN_LEFT, true, NULL);
}

EngineResult fps_ui_cards_build_header(const FpsUiHudWidgetsContext *ctx)
{
    if (ctx == NULL || ctx->renderer == NULL || ctx->snapshot == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    FpsUiRenderer *r = ctx->renderer;
    const FpsRenderSnapshot *s = ctx->snapshot;
    const UiRect *hdr = &r->layout.header_rect;
    if (hdr->width <= FPS_UI_CARD_F32_ZERO || hdr->height <= FPS_UI_CARD_F32_ZERO) return ENGINE_RESULT_OK;

    const AssetFontAtlas *font = NULL;
    RhiTextureHandle ftex = RHI_TEXTURE_HANDLE_INVALID;
    fps_ui_renderer_resolve_font(r, &font, &ftex);
    if (font == NULL) { font = r->font_regular; ftex = r->font_texture_regular; }
    if (font == NULL) return ENGINE_RESULT_OK;

    char k_val[FPS_UI_CARD_BUF_SIZE] = {0}, s_val[FPS_UI_CARD_BUF_SIZE] = {0};
    snprintf(k_val, sizeof(k_val), "%u", s->kill_count);
    snprintf(s_val, sizeof(s_val), "%u", s->score);

    const char *klbl = fps_hud_text(ctx->texts, FPS_HUD_KILLS);
    const char *slbl = fps_hud_text(ctx->texts, FPS_HUD_SCORE);
    StringView k_title = string_view_from_cstr(klbl != NULL ? klbl : FPS_UI_CARD_LABEL_KILLS);
    StringView s_title = string_view_from_cstr(slbl != NULL ? slbl : FPS_UI_CARD_LABEL_SCORE);

    float sc = r->layout.scale > FPS_UI_CARD_F32_ZERO ? r->layout.scale : FPS_UI_CARD_F32_ONE;
    float gap = (r->theme.gap_spacing > FPS_UI_CARD_F32_ZERO ? r->theme.gap_spacing : FPS_UI_CARD_GAP) * sc;
    float row_h = (hdr->height - gap) * FPS_UI_CARD_F32_HALF;

    UiRect r_kills = { hdr->x, hdr->y, hdr->width, row_h };
    UiRect r_score = { hdr->x, hdr->y + row_h + gap, hdr->width, row_h };

    EngineResult res = fps_ui_cards_draw_stat(r, r_kills, FPS_UI_ICON_SKULL, k_title, string_view_from_cstr(k_val), FPS_UI_CARD_COLOR_ACCENT_KILLS, font, ftex);
    if (engine_result_is_ok(res)) res = fps_ui_cards_draw_stat(r, r_score, FPS_UI_ICON_STAR, s_title, string_view_from_cstr(s_val), FPS_UI_CARD_COLOR_ACCENT_SCORE, font, ftex);
    return res;
}
