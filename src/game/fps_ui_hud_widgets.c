#include "game/fps_ui_hud_widgets.h"
#include <stdio.h>
#include <string.h>
#include "core/core_defs.h"
#include "game/fps_recoil.h"
#include "game/fps_scope_overlay.h"
#include "game/fps_monster_defs.h"
#include "game/fps_ui_renderer.h"
#include "game/fps_weapon_defs.h"
#include "math/scalar_ops.h"

static EngineResult add_panels_4(FpsUiRenderer *r, const UiRect *rects, Vec4 color)
{
    for (size_t i = INDEX_FIRST; i < FPS_UI_WIDGETS_QUAD_COUNT_FOUR; ++i) {
        EngineResult res = fps_ui_renderer_add_panel(r, rects[i].x, rects[i].y, rects[i].width, rects[i].height, color, NULL);
        if (engine_result_is_error(res)) return res;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_hud_widgets_build_crosshair(const FpsUiHudWidgetsContext *ctx)
{
    if (ctx == NULL || ctx->renderer == NULL || ctx->snapshot == NULL || ctx->hud_model == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    FpsUiRenderer *r = ctx->renderer;
    const FpsRenderSnapshot *s = ctx->snapshot;
    float cx = r->canvas_width * FPS_UI_WIDGETS_F32_HALF, cy = r->canvas_height * FPS_UI_WIDGETS_F32_HALF;
    float eff = fps_recoil_compute_effective_spread(&s->weapons.recoil, &s->weapons.settings.weapons[s->weapons.active_slot], &s->player);
    float gap = (float)fps_recoil_crosshair_gap(eff), hl = FPS_UI_CROSSHAIR_HALF_LEN, th = FPS_UI_CROSSHAIR_THICK, hth = th * FPS_UI_WIDGETS_F32_HALF;
    const UiRect ch_rects[FPS_UI_WIDGETS_QUAD_COUNT_FOUR] = {
        { cx - hth, cy - gap - hl, th, hl }, { cx - hth, cy + gap, th, hl },
        { cx - gap - hl, cy - hth, hl, th }, { cx + gap, cy - hth, hl, th }
    };
    float cha = fps_scope_overlay_crosshair_alpha(s->weapons.active_slot, s->weapons.aim.blend);
    Vec4 ch_col = FPS_UI_COLOR_CROSSHAIR;
    ch_col.w *= cha;
    EngineResult res = (ch_col.w > FPS_UI_WIDGETS_F32_ZERO) ? add_panels_4(r, ch_rects, ch_col) : ENGINE_RESULT_OK;
    if (engine_result_is_error(res)) return res;
    res = fps_scope_overlay_build_widgets(r, s);
    if (engine_result_is_error(res)) return res;
    bool hm_active = false;
    Vec4 hm_col = FPS_UI_COLOR_HIT_MARKER;
    engine_result_ignore(fps_ui_feedback_get_hit_marker(&r->feedback, &hm_active, &hm_col));
    if (!hm_active && !ctx->hud_model->crosshair_hit_marker) return ENGINE_RESULT_OK;
    float ml = FPS_UI_HIT_MARKER_LEN, mo = FPS_UI_HIT_MARKER_OFFSET;
    const UiRect hm_rects[FPS_UI_WIDGETS_QUAD_COUNT_FOUR] = {
        { cx - mo - ml, cy - mo - ml, ml, th }, { cx + mo, cy - mo - ml, ml, th },
        { cx - mo - ml, cy + mo, ml, th }, { cx + mo, cy + mo, ml, th }
    };
    return add_panels_4(r, hm_rects, hm_col);
}

EngineResult fps_ui_hud_widgets_build_player(const FpsUiHudWidgetsContext *ctx)
{
    if (ctx == NULL || ctx->renderer == NULL || ctx->snapshot == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    FpsUiRenderer *r = ctx->renderer;
    const FpsPlayer *p = &ctx->snapshot->player;
    const UiRect *sr = &r->layout.status_rect, *hr = &r->layout.health_bar_rect;
    EngineResult res = fps_ui_renderer_add_panel(r, sr->x, sr->y, sr->width, sr->height, FPS_UI_COLOR_PANEL_BG, NULL);
    if (engine_result_is_ok(res)) res = fps_ui_renderer_add_panel(r, hr->x, hr->y, hr->width, hr->height, FPS_UI_COLOR_HEALTH_BG, NULL);
    float max_hp = p->max_health > FPS_UI_WIDGETS_U32_ZERO ? (float)p->max_health : (float)FPS_UI_WIDGETS_U32_HUNDRED;
    float hp_ratio = math_clamp_f32((float)p->health / max_hp, FPS_UI_WIDGETS_F32_ZERO, FPS_UI_WIDGETS_F32_ONE);
    Vec4 hp_col = p->health <= FPS_UI_WIDGETS_HEALTH_LOW_THRESHOLD ? FPS_UI_COLOR_HEALTH_LOW : FPS_UI_COLOR_HEALTH_FILL;
    if (engine_result_is_ok(res)) res = fps_ui_renderer_add_panel(r, hr->x, hr->y, hr->width * hp_ratio, hr->height, hp_col, NULL);
    if (engine_result_is_error(res)) return res;

    char hp_str[FPS_UI_WIDGETS_TEXT_BUF_SIZE] = {0}, noise_str[FPS_UI_WIDGETS_TEXT_BUF_SIZE] = {0};
    const char *hp_lbl = fps_hud_text(ctx->texts, FPS_HUD_HP);
    snprintf(hp_str, sizeof(hp_str), FPS_UI_WIDGETS_FMT_HP, hp_lbl != NULL ? hp_lbl : FPS_UI_FMT_STR, p->health);
    const char *noise_lbl = fps_hud_text(ctx->texts, FPS_HUD_NOISE);
    snprintf(noise_str, sizeof(noise_str), FPS_UI_WIDGETS_FMT_NOISE, noise_lbl != NULL ? noise_lbl : FPS_UI_FMT_STR, (uint32_t)p->noise_radius);

    const AssetFontAtlas *font = NULL;
    RhiTextureHandle ftex = RHI_TEXTURE_HANDLE_INVALID;
    fps_ui_renderer_resolve_font(r, &font, &ftex);
    if (font != NULL) {
        res = fps_ui_renderer_add_text_box(r, r->layout.health_num_rect, string_view_from_cstr(hp_str), font, ftex, FPS_UI_COLOR_WHITE, UI_TEXT_ALIGN_LEFT, true, NULL);
        if (engine_result_is_error(res)) return res;
    }
    const char *st = p->stance == FPS_STANCE_CROUCH ? fps_hud_text(ctx->texts, FPS_HUD_CROUCH) : (p->stance == FPS_STANCE_PRONE ? fps_hud_text(ctx->texts, FPS_HUD_PRONE) : fps_hud_text(ctx->texts, FPS_HUD_STAND));
    if (st == NULL) st = FPS_UI_STANCE_STAND;
    if (r->font_regular != NULL) {
        res = fps_ui_renderer_add_text_box(r, r->layout.stance_rect, string_view_from_cstr(st), r->font_regular, r->font_texture_regular, FPS_UI_COLOR_TEXT_DIM, UI_TEXT_ALIGN_LEFT, false, NULL);
        if (engine_result_is_error(res)) return res;
        res = fps_ui_renderer_add_text_box(r, r->layout.noise_bar_rect, string_view_from_cstr(noise_str), r->font_regular, r->font_texture_regular, FPS_UI_COLOR_NOISE, UI_TEXT_ALIGN_LEFT, false, NULL);
        if (engine_result_is_error(res)) return res;
    }
    return ENGINE_RESULT_OK;
}

static const char *resolve_wname(const FpsHudTexts *texts, uint32_t slot)
{
    static const FpsHudTextId wids[] = { FPS_HUD_AK47, FPS_HUD_P90, FPS_HUD_GLOCK, FPS_HUD_KNIFE, FPS_HUD_SHOTGUN, FPS_HUD_SNIPER };
    const char *t = slot < (sizeof(wids) / sizeof(wids[INDEX_FIRST])) ? fps_hud_text(texts, wids[slot]) : NULL;
    return t != NULL ? t : FPS_UI_WEAPON_NAME_UNKNOWN;
}

static float compute_reload_progress(const FpsWeaponSlot *cur, uint32_t active_slot)
{
    bool is_tube = (cur->reload.reload_type == FPS_RELOAD_TYPE_SHOTGUN_TUBE || active_slot == FPS_WEAPON_SHOTGUN);
    if (is_tube) {
        uint32_t shells = cur->reload.shells_to_insert > FPS_UI_WIDGETS_U32_ZERO ? cur->reload.shells_to_insert : FPS_UI_WIDGETS_U32_ONE;
        float t_ins = cur->reload.timeline.stages[FPS_RELOAD_STAGE_INSERT];
        float dur = FPS_UI_WIDGETS_F32_ONE;
        if (t_ins > FPS_UI_WIDGETS_F32_ZERO) {
            dur = cur->reload.timeline.stages[FPS_RELOAD_STAGE_LOWER] + ((float)shells * t_ins) + cur->reload.timeline.stages[FPS_RELOAD_STAGE_READY];
        } else {
            float base_d = cur->reload.timeline.duration > FPS_UI_WIDGETS_F32_ZERO ? cur->reload.timeline.duration : (cur->reload.stage_duration > FPS_UI_WIDGETS_F32_ZERO ? cur->reload.stage_duration : FPS_UI_WIDGETS_F32_ONE);
            dur = base_d * (float)shells;
        }
        float st_d = cur->reload.stage_duration > FPS_UI_WIDGETS_F32_ZERO ? cur->reload.stage_duration : FPS_UI_WIDGETS_F32_ONE;
        float min_el = (t_ins <= FPS_UI_WIDGETS_F32_ZERO && cur->reload.shells_inserted > FPS_UI_WIDGETS_U32_ZERO) ? ((float)cur->reload.shells_inserted * st_d) : FPS_UI_WIDGETS_F32_ZERO;
        float el = cur->reload.elapsed < min_el ? (min_el + cur->reload.timer) : cur->reload.elapsed;
        return math_clamp_f32(el / dur, FPS_UI_WIDGETS_F32_ZERO, FPS_UI_WIDGETS_F32_ONE);
    }
    float dur = cur->reload.timeline.duration > FPS_UI_WIDGETS_F32_ZERO ? cur->reload.timeline.duration : (cur->reload.stage_duration > FPS_UI_WIDGETS_F32_ZERO ? cur->reload.stage_duration : FPS_UI_WIDGETS_F32_ONE);
    return math_clamp_f32(cur->reload.elapsed / dur, FPS_UI_WIDGETS_F32_ZERO, FPS_UI_WIDGETS_F32_ONE);
}

EngineResult fps_ui_hud_widgets_build_weapon(const FpsUiHudWidgetsContext *ctx)
{
    if (ctx == NULL || ctx->renderer == NULL || ctx->snapshot == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    FpsUiRenderer *r = ctx->renderer;
    const FpsWeaponInventory *w = &ctx->snapshot->weapons;
    const AssetFontAtlas *font = NULL;
    RhiTextureHandle ftex = RHI_TEXTURE_HANDLE_INVALID;
    fps_ui_renderer_resolve_font(r, &font, &ftex);
    if (font == NULL) return ENGINE_RESULT_OK;
    const UiRect *wr = &r->layout.weapon_rect;
    EngineResult res = fps_ui_renderer_add_panel(r, wr->x, wr->y, wr->width, wr->height, FPS_UI_COLOR_PANEL_BG, NULL);
    if (engine_result_is_error(res)) return res;
    res = fps_ui_renderer_add_text_box(r, r->layout.weapon_name_rect, string_view_from_cstr(resolve_wname(ctx->texts, w->active_slot)), font, ftex, FPS_UI_COLOR_WHITE, UI_TEXT_ALIGN_LEFT, true, NULL);
    if (engine_result_is_error(res)) return res;

    const FpsWeaponSlot *cur = &w->slots[w->active_slot];
    if (w->active_slot == FPS_WEAPON_KNIFE) {
        const char *ml = fps_hud_text(ctx->texts, FPS_HUD_MELEE);
        return fps_ui_renderer_add_text_box(r, r->layout.ammo_mag_rect, string_view_from_cstr(ml != NULL ? ml : FPS_UI_TEXT_MELEE), font, ftex, FPS_UI_COLOR_TEXT_DIM, UI_TEXT_ALIGN_LEFT, false, NULL);
    }
    if (!cur->reload.has_magazine) {
        const char *nml = fps_hud_text(ctx->texts, FPS_HUD_NO_MAG);
        res = fps_ui_renderer_add_text_box(r, r->layout.ammo_mag_rect, string_view_from_cstr(nml != NULL ? nml : FPS_UI_TEXT_MAG_ABSENT), font, ftex, FPS_UI_COLOR_MAG_ABSENT, UI_TEXT_ALIGN_LEFT, true, NULL);
        if (engine_result_is_error(res)) return res;
    }
    if (cur->is_reloading) {
        const char *rl = fps_hud_text(ctx->texts, FPS_HUD_RELOADING);
        UiRect rbox = cur->reload.has_magazine ? (UiRect){ r->layout.ammo_mag_rect.x, r->layout.ammo_mag_rect.y, r->layout.weapon_name_rect.width, r->layout.ammo_mag_rect.height } : r->layout.ammo_reserve_rect;
        res = fps_ui_renderer_add_text_box(r, rbox, string_view_from_cstr(rl != NULL ? rl : FPS_UI_TEXT_RELOADING), font, ftex, FPS_UI_COLOR_TEXT_DIM, UI_TEXT_ALIGN_LEFT, false, NULL);
        float prog = compute_reload_progress(cur, w->active_slot);
        float sc = r->layout.scale > FPS_UI_WIDGETS_F32_ZERO ? r->layout.scale : FPS_UI_WIDGETS_F32_ONE;
        float pad = FPS_UI_RELOAD_BAR_PAD * sc, bh = FPS_UI_RELOAD_BAR_H * sc;
        float bw = wr->width - (pad * FPS_UI_WIDGETS_F32_TWO), by = wr->y + wr->height - bh - (FPS_UI_WIDGETS_F32_TWO * sc);
        if (engine_result_is_ok(res)) res = fps_ui_renderer_add_panel(r, wr->x + pad, by, bw, bh, FPS_UI_COLOR_RELOAD_BG, NULL);
        if (engine_result_is_ok(res)) res = fps_ui_renderer_add_panel(r, wr->x + pad, by, bw * prog, bh, FPS_UI_COLOR_RELOAD_BAR, NULL);
        return res;
    }
    char mag_str[FPS_UI_WIDGETS_TEXT_BUF_SIZE] = {0}, res_str[FPS_UI_WIDGETS_TEXT_BUF_SIZE] = {0};
    snprintf(mag_str, sizeof(mag_str), FPS_UI_WIDGETS_FMT_AMMO_MAG, cur->current_mag);
    snprintf(res_str, sizeof(res_str), FPS_UI_WIDGETS_FMT_AMMO_RES, cur->reserve_ammo);
    if (cur->reload.has_magazine) {
        Vec4 ac = fps_ui_feedback_is_low_ammo(cur, &w->settings, w->active_slot) ? FPS_UI_FEEDBACK_COLOR_LOW_AMMO : FPS_UI_COLOR_TEXT_DIM;
        res = fps_ui_renderer_add_text_box(r, r->layout.ammo_mag_rect, string_view_from_cstr(mag_str), font, ftex, ac, UI_TEXT_ALIGN_LEFT, true, NULL);
    }
    if (engine_result_is_ok(res)) res = fps_ui_renderer_add_text_box(r, r->layout.ammo_reserve_rect, string_view_from_cstr(res_str), font, ftex, FPS_UI_COLOR_TEXT_DIM, UI_TEXT_ALIGN_LEFT, true, NULL);
    return res;
}

EngineResult fps_ui_hud_widgets_build_tooltip(const FpsUiHudWidgetsContext *ctx)
{
    if (ctx == NULL || ctx->renderer == NULL || ctx->hud_model == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    FpsUiRenderer *r = ctx->renderer;
    const FpsInteractionTooltip *t = &ctx->hud_model->tooltip;
    if (!t->is_visible || r->font_regular == NULL) return ENGINE_RESULT_OK;
    float alpha = FPS_UI_WIDGETS_F32_ONE;
    engine_result_ignore(fps_ui_feedback_get_tooltip_alpha(&r->feedback, &alpha));
    if (alpha <= FPS_UI_WIDGETS_F32_ZERO) return ENGINE_RESULT_OK;

    const UiRect *tr = &r->layout.tooltip_rect;
    Vec4 bg_col = FPS_UI_COLOR_PANEL_BG;
    bg_col.w *= alpha;
    EngineResult res = fps_ui_renderer_add_panel(r, tr->x, tr->y, tr->width, tr->height, bg_col, NULL);
    if (engine_result_is_error(res)) return res;
    Vec4 key_col = t->is_available ? FPS_UI_COLOR_TOOLTIP_KEY : FPS_UI_COLOR_TOOLTIP_LOCKED;
    Vec4 act_col = t->is_available ? FPS_UI_COLOR_WHITE : FPS_UI_COLOR_TOOLTIP_LOCKED;
    key_col.w *= alpha;
    act_col.w *= alpha;
    if (t->key_label[FPS_UI_WIDGETS_U32_ZERO] != FPS_UI_WIDGETS_CHAR_NULL) {
        const UiRect *kr = &r->layout.tooltip_keycap_rect;
        Vec4 kbg = FPS_UI_COLOR_HEALTH_BG;
        kbg.w *= alpha;
        res = fps_ui_renderer_add_panel(r, kr->x, kr->y, kr->width, kr->height, kbg, NULL);
        if (engine_result_is_ok(res)) res = fps_ui_renderer_add_text_box(r, *kr, string_view_from_cstr(t->key_label), r->font_regular, r->font_texture_regular, key_col, UI_TEXT_ALIGN_CENTER, false, NULL);
        if (engine_result_is_error(res)) return res;
    }
    if (t->action_label[FPS_UI_WIDGETS_U32_ZERO] != FPS_UI_WIDGETS_CHAR_NULL) {
        const UiRect *ar = &r->layout.tooltip_action_rect;
        res = fps_ui_renderer_add_text_box(r, *ar, string_view_from_cstr(t->action_label), r->font_regular, r->font_texture_regular, act_col, UI_TEXT_ALIGN_LEFT, false, NULL);
    }
    return res;
}

EngineResult fps_ui_hud_widgets_build_enemy_bars(const FpsUiHudWidgetsContext *ctx)
{
    if (ctx == NULL || ctx->renderer == NULL || ctx->hud_model == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    FpsUiRenderer *r = ctx->renderer;
    const FpsHudModel *m = ctx->hud_model;
    for (uint32_t i = FPS_UI_WIDGETS_U32_ZERO; i < m->enemy_bar_count; ++i) {
        const FpsHudEnemyBar *b = &m->enemy_bars[i];
        if (!b->is_visible) continue;
        EngineResult res = fps_ui_renderer_add_panel(r, b->screen_x, b->screen_y, b->bar_width, b->bar_height, FPS_UI_COLOR_ENEMY_BG, NULL);
        if (engine_result_is_ok(res) && b->trail_width > b->fill_width) res = fps_ui_renderer_add_panel(r, b->screen_x, b->screen_y, b->trail_width, b->bar_height, FPS_UI_COLOR_ENEMY_TRAIL, NULL);
        Vec4 fc = (b->role == FPS_MONSTER_ROLE_TRAINING) ? FPS_MENU_COLOR_KEY_ACCENT : FPS_UI_COLOR_ENEMY_FILL;
        if (engine_result_is_ok(res)) res = fps_ui_renderer_add_panel(r, b->screen_x, b->screen_y, b->fill_width, b->bar_height, fc, NULL);
        if (engine_result_is_error(res)) return res;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_hud_widgets_build_header(const FpsUiHudWidgetsContext *ctx)
{
    if (ctx == NULL || ctx->renderer == NULL || ctx->snapshot == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    FpsUiRenderer *r = ctx->renderer;
    const FpsRenderSnapshot *s = ctx->snapshot;
    const UiRect *hdr = &r->layout.header_rect;
    if (hdr->width <= FPS_UI_WIDGETS_F32_ZERO || hdr->height <= FPS_UI_WIDGETS_F32_ZERO || r->font_regular == NULL) return ENGINE_RESULT_OK;
    char kbuf[FPS_UI_WIDGETS_TEXT_BUF_SIZE] = {0}, sbuf[FPS_UI_WIDGETS_TEXT_BUF_SIZE] = {0};
    const char *klbl = fps_hud_text(ctx->texts, FPS_HUD_KILLS);
    snprintf(kbuf, sizeof(kbuf), FPS_UI_WIDGETS_FMT_KILLS, klbl != NULL ? klbl : FPS_UI_FMT_STR, s->kill_count);
    const char *slbl = fps_hud_text(ctx->texts, FPS_HUD_SCORE);
    snprintf(sbuf, sizeof(sbuf), FPS_UI_WIDGETS_FMT_SCORE, slbl != NULL ? slbl : FPS_UI_FMT_STR, s->score);
    float sc = r->layout.scale > FPS_UI_WIDGETS_F32_ZERO ? r->layout.scale : FPS_UI_WIDGETS_F32_ONE;
    float gap = (r->theme.gap_spacing > FPS_UI_WIDGETS_F32_ZERO ? r->theme.gap_spacing : FPS_UI_RELOAD_BAR_PAD) * sc;
    float col_w = (hdr->width - gap) * FPS_UI_WIDGETS_F32_HALF;
    UiRect krect = { hdr->x, hdr->y, col_w, hdr->height }, srect = { hdr->x + col_w + gap, hdr->y, col_w, hdr->height };
    EngineResult res = fps_ui_renderer_add_text_box(r, krect, string_view_from_cstr(kbuf), r->font_regular, r->font_texture_regular, FPS_UI_COLOR_WHITE, UI_TEXT_ALIGN_LEFT, true, NULL);
    if (engine_result_is_ok(res)) res = fps_ui_renderer_add_text_box(r, srect, string_view_from_cstr(sbuf), r->font_regular, r->font_texture_regular, FPS_MENU_COLOR_TITLE, UI_TEXT_ALIGN_LEFT, true, NULL);
    return res;
}

static bool compute_widget_ink_rect(const UiWidget *w, UiRect *out_ink)
{
    if (w == NULL || !w->visible || w->is_shadow || w->type != UI_WIDGET_TYPE_TEXT || w->shaped.quad_count == FPS_UI_U32_ZERO || w->shaped.quads == NULL) return false;
    float sc = w->text_scale > FPS_UI_F32_ZERO ? w->text_scale : FPS_UI_F32_ONE;
    float min_x = FPS_UI_F32_LARGE, min_y = FPS_UI_F32_LARGE, max_x = -FPS_UI_F32_LARGE, max_y = -FPS_UI_F32_LARGE;
    for (uint32_t q = FPS_UI_U32_ZERO; q < w->shaped.quad_count; ++q) {
        for (uint32_t v = FPS_UI_U32_ZERO; v < UI_VERTICES_PER_QUAD; ++v) {
            float vx = w->computed_rect.x + (w->shaped.quads[q].vertices[v].position.x * sc);
            float vy = w->computed_rect.y + (w->shaped.quads[q].vertices[v].position.y * sc);
            if (vx < min_x) min_x = vx;
            if (vy < min_y) min_y = vy;
            if (vx > max_x) max_x = vx;
            if (vy > max_y) max_y = vy;
        }
    }
    *out_ink = (UiRect){ min_x, min_y, max_x - min_x, max_y - min_y };
    return (max_x > min_x && max_y > min_y);
}

static bool ink_rects_overlap(const UiRect *a, const UiRect *b)
{
    if (a->x + a->width <= b->x + FPS_UI_INK_EPSILON || b->x + b->width <= a->x + FPS_UI_INK_EPSILON) return false;
    if (a->y + a->height <= b->y + FPS_UI_INK_EPSILON || b->y + b->height <= a->y + FPS_UI_INK_EPSILON) return false;
    return true;
}

EngineResult fps_ui_renderer_validate_ink_bounds(const FpsUiRenderer *r)
{
    if (r == NULL || !r->is_initialized) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (engine_result_is_error(fps_hud_layout_validate_no_overlap(&r->layout, r->canvas_width, r->canvas_height))) return ENGINE_RESULT_ERR_CORRUPT_STATE;
    for (uint32_t i = FPS_UI_U32_ZERO; i < r->tree.widget_count; ++i) {
        const UiWidget *wi = &r->tree.widgets[i];
        UiRect ink_i = {0};
        if (!compute_widget_ink_rect(wi, &ink_i)) continue;
        if (ink_i.x < -FPS_UI_INK_EPSILON || ink_i.y < -FPS_UI_INK_EPSILON || ink_i.x + ink_i.width > r->canvas_width + FPS_UI_INK_EPSILON || ink_i.y + ink_i.height > r->canvas_height + FPS_UI_INK_EPSILON) {
            return ENGINE_RESULT_ERR_CORRUPT_STATE;
        }
        if (wi->computed_rect.width > FPS_UI_F32_ZERO && wi->computed_rect.height > FPS_UI_F32_ZERO) {
            if (ink_i.x < wi->computed_rect.x - FPS_UI_INK_EPSILON || ink_i.y < wi->computed_rect.y - FPS_UI_INK_EPSILON ||
                ink_i.x + ink_i.width > wi->computed_rect.x + wi->computed_rect.width + FPS_UI_INK_EPSILON ||
                ink_i.y + ink_i.height > wi->computed_rect.y + wi->computed_rect.height + FPS_UI_INK_EPSILON) {
                return ENGINE_RESULT_ERR_CORRUPT_STATE;
            }
        }
        bool i_is_menu = (i >= r->menu_widget_start_index);
        for (uint32_t j = i + FPS_UI_U32_ONE; j < r->tree.widget_count; ++j) {
            if ((j >= r->menu_widget_start_index) != i_is_menu) continue;
            UiRect ink_j = {0};
            if (!compute_widget_ink_rect(&r->tree.widgets[j], &ink_j)) continue;
            if (ink_rects_overlap(&ink_i, &ink_j)) return ENGINE_RESULT_ERR_CORRUPT_STATE;
        }
    }
    if (r->menu.active_screen != FPS_MENU_SCREEN_NONE) {
        for (uint32_t a = FPS_UI_U32_ZERO; a < r->menu.item_count; ++a) {
            for (uint32_t b = a + FPS_UI_U32_ONE; b < r->menu.item_count; ++b) {
                if (ink_rects_overlap(&r->menu.items[a].rect, &r->menu.items[b].rect)) return ENGINE_RESULT_ERR_CORRUPT_STATE;
            }
        }
    }
    return ENGINE_RESULT_OK;
}
