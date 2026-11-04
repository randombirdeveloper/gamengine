#include "game/fps_ui_renderer.h"
#include <stdio.h>
#include <string.h>
#include "core/core_defs.h"
#include "game/fps_recoil.h"
#include "game/fps_weapon_defs.h"
#include "math/scalar_ops.h"

static EngineResult add_panel(
    FpsUiRenderer *r, float x, float y, float w, float h, Vec4 col, uint32_t *out_idx)
{
    UiTransform tf = { .rect = (UiRect){ x, y, w, h } };
    uint32_t idx = UI_WIDGET_INVALID_INDEX;
    EngineResult res = ui_widget_tree_create_panel(&r->tree, UI_WIDGET_INVALID_INDEX, &tf, col, &idx);
    if (engine_result_is_ok(res)) {
        r->tree.widgets[idx].texture = r->white_texture;
        if (out_idx != NULL) *out_idx = idx;
    }
    return res;
}

static EngineResult add_text(
    FpsUiRenderer *r, float x, float y, StringView text, const AssetFontAtlas *font,
    RhiTextureHandle font_tex, Vec4 color, UiTextAlign align, bool shadow, uint32_t *out_idx)
{
    if (shadow) {
        UiTransform stf = { .rect = (UiRect){ x + FPS_UI_FEEDBACK_SHADOW_OFFSET, y + FPS_UI_FEEDBACK_SHADOW_OFFSET, FPS_UI_F32_ZERO, FPS_UI_F32_ZERO } };
        uint32_t s_idx = UI_WIDGET_INVALID_INDEX;
        EngineResult s_res = ui_widget_tree_create_text_direct(&r->tree, UI_WIDGET_INVALID_INDEX, &stf, text, font, font_tex, FPS_UI_FEEDBACK_COLOR_SHADOW, align, &s_idx);
        if (engine_result_is_error(s_res)) return s_res;
    }
    UiTransform tf = { .rect = (UiRect){ x, y, FPS_UI_F32_ZERO, FPS_UI_F32_ZERO } };
    uint32_t idx = UI_WIDGET_INVALID_INDEX;
    EngineResult res = ui_widget_tree_create_text_direct(&r->tree, UI_WIDGET_INVALID_INDEX, &tf, text, font, font_tex, color, align, &idx);
    if (engine_result_is_ok(res) && out_idx != NULL) *out_idx = idx;
    return res;
}

static void resolve_font_pair(
    const FpsUiRenderer *r, const AssetFontAtlas **out_font, RhiTextureHandle *out_tex)
{
    *out_font = r->font_bold != NULL ? r->font_bold : r->font_regular;
    *out_tex = rhi_texture_handle_is_valid(r->font_texture_bold) ? r->font_texture_bold : r->font_texture_regular;
}

static EngineResult add_panels_4(FpsUiRenderer *r, const UiRect *rects, Vec4 color)
{
    for (size_t i = INDEX_FIRST; i < FPS_UI_U32_FOUR; ++i) {
        EngineResult res = add_panel(r, rects[i].x, rects[i].y, rects[i].width, rects[i].height, color, NULL);
        if (engine_result_is_error(res)) return res;
    }
    return ENGINE_RESULT_OK;
}

static EngineResult build_crosshair(FpsUiRenderer *r, const FpsRenderSnapshot *s, const FpsHudModel *m)
{
    float cx = r->canvas_width * FPS_UI_F32_HALF, cy = r->canvas_height * FPS_UI_F32_HALF;
    float eff = fps_recoil_compute_effective_spread(&s->weapons.recoil, &s->weapons.settings.weapons[s->weapons.active_slot], &s->player);
    float gap = (float)fps_recoil_crosshair_gap(eff), hl = FPS_UI_CROSSHAIR_HALF_LEN, th = FPS_UI_CROSSHAIR_THICK, hth = th * FPS_UI_F32_HALF;
    const UiRect ch_rects[FPS_UI_U32_FOUR] = {
        { cx - hth, cy - gap - hl, th, hl }, { cx - hth, cy + gap, th, hl },
        { cx - gap - hl, cy - hth, hl, th }, { cx + gap, cy - hth, hl, th }
    };
    EngineResult res = add_panels_4(r, ch_rects, FPS_UI_COLOR_CROSSHAIR);
    if (engine_result_is_error(res) || !m->crosshair_hit_marker) return res;
    float ml = FPS_UI_HIT_MARKER_LEN, mo = FPS_UI_HIT_MARKER_OFFSET;
    Vec4 hm_col = r->feedback.is_kill_active ? FPS_UI_FEEDBACK_COLOR_KILL : FPS_UI_COLOR_HIT_MARKER;
    const UiRect hm_rects[FPS_UI_U32_FOUR] = {
        { cx - mo - ml, cy - mo - ml, ml, th }, { cx + mo, cy - mo - ml, ml, th },
        { cx - mo - ml, cy + mo, ml, th }, { cx + mo, cy + mo, ml, th }
    };
    return add_panels_4(r, hm_rects, hm_col);
}

static EngineResult build_player_hud(FpsUiRenderer *r, const FpsPlayer *p)
{
    const UiRect *sr = &r->layout.status_rect, *hr = &r->layout.health_bar_rect;
    EngineResult res = add_panel(r, sr->x, sr->y, sr->width, sr->height, FPS_UI_COLOR_PANEL_BG, NULL);
    if (engine_result_is_ok(res)) res = add_panel(r, hr->x, hr->y, hr->width, hr->height, FPS_UI_COLOR_HEALTH_BG, NULL);
    float max_hp = p->max_health > FPS_UI_U32_ZERO ? (float)p->max_health : (float)FPS_UI_U32_HUNDRED;
    float hp_ratio = math_clamp_f32((float)p->health / max_hp, FPS_UI_F32_ZERO, FPS_UI_F32_ONE);
    Vec4 hp_col = p->health <= FPS_UI_HEALTH_LOW_THRESHOLD ? FPS_UI_COLOR_HEALTH_LOW : FPS_UI_COLOR_HEALTH_FILL;
    if (engine_result_is_ok(res)) res = add_panel(r, hr->x, hr->y, hr->width * hp_ratio, hr->height, hp_col, NULL);
    if (engine_result_is_error(res)) return res;

    char hp_str[FPS_UI_TEXT_BUF_SIZE] = {0}, noise_str[FPS_UI_TEXT_BUF_SIZE] = {0};
    snprintf(hp_str, sizeof(hp_str), FPS_UI_FMT_HP, p->health);
    snprintf(noise_str, sizeof(noise_str), FPS_UI_FMT_NOISE, (uint32_t)p->noise_radius);
    const AssetFontAtlas *font = NULL;
    RhiTextureHandle ftex = RHI_TEXTURE_HANDLE_INVALID;
    resolve_font_pair(r, &font, &ftex);
    if (font != NULL) {
        res = add_text(r, r->layout.health_num_rect.x, r->layout.health_num_rect.y, string_view_from_cstr(hp_str), font, ftex, FPS_UI_COLOR_WHITE, UI_TEXT_ALIGN_LEFT, true, NULL);
        if (engine_result_is_error(res)) return res;
    }
    const char *st = p->stance == FPS_STANCE_CROUCH ? FPS_UI_STANCE_CROUCH : (p->stance == FPS_STANCE_PRONE ? FPS_UI_STANCE_PRONE : FPS_UI_STANCE_STAND);
    if (r->font_regular != NULL) {
        res = add_text(r, r->layout.stance_rect.x, r->layout.stance_rect.y, string_view_from_cstr(st), r->font_regular, r->font_texture_regular, FPS_UI_COLOR_TEXT_DIM, UI_TEXT_ALIGN_LEFT, false, NULL);
        if (engine_result_is_error(res)) return res;
        res = add_text(r, r->layout.noise_bar_rect.x, r->layout.noise_bar_rect.y, string_view_from_cstr(noise_str), r->font_regular, r->font_texture_regular, FPS_UI_COLOR_NOISE, UI_TEXT_ALIGN_LEFT, false, NULL);
        if (engine_result_is_error(res)) return res;
    }
    return ENGINE_RESULT_OK;
}

static const char *resolve_weapon_name(uint32_t slot)
{
    static const char * const names[] = {
        FPS_UI_WEAPON_NAME_AK47, FPS_UI_WEAPON_NAME_P90, FPS_UI_WEAPON_NAME_GLOCK,
        FPS_UI_WEAPON_NAME_KNIFE, FPS_UI_WEAPON_NAME_SHOTGUN
    };
    return slot < (sizeof(names) / sizeof(names[INDEX_FIRST])) ? names[slot] : FPS_UI_WEAPON_NAME_UNKNOWN;
}

static EngineResult build_weapon_hud(FpsUiRenderer *r, const FpsWeaponInventory *w)
{
    const AssetFontAtlas *font = NULL;
    RhiTextureHandle ftex = RHI_TEXTURE_HANDLE_INVALID;
    resolve_font_pair(r, &font, &ftex);
    if (font == NULL) return ENGINE_RESULT_OK;
    const UiRect *wr = &r->layout.weapon_rect;
    EngineResult res = add_panel(r, wr->x, wr->y, wr->width, wr->height, FPS_UI_COLOR_PANEL_BG, NULL);
    if (engine_result_is_error(res)) return res;
    res = add_text(r, r->layout.weapon_name_rect.x, r->layout.weapon_name_rect.y, string_view_from_cstr(resolve_weapon_name(w->active_slot)), font, ftex, FPS_UI_COLOR_WHITE, UI_TEXT_ALIGN_LEFT, true, NULL);
    if (engine_result_is_error(res)) return res;

    const FpsWeaponSlot *cur = &w->slots[w->active_slot];
    if (w->active_slot == FPS_WEAPON_KNIFE) {
        return add_text(r, r->layout.ammo_mag_rect.x, r->layout.ammo_mag_rect.y, string_view_from_cstr(FPS_UI_TEXT_MELEE), font, ftex, FPS_UI_COLOR_TEXT_DIM, UI_TEXT_ALIGN_LEFT, false, NULL);
    }
    if (!cur->reload.has_magazine) {
        return add_text(r, r->layout.ammo_mag_rect.x, r->layout.ammo_mag_rect.y, string_view_from_cstr(FPS_UI_TEXT_MAG_ABSENT), font, ftex, FPS_UI_COLOR_MAG_ABSENT, UI_TEXT_ALIGN_LEFT, true, NULL);
    }
    if (cur->is_reloading) {
        res = add_text(r, r->layout.ammo_mag_rect.x, r->layout.ammo_mag_rect.y, string_view_from_cstr(FPS_UI_TEXT_RELOADING), font, ftex, FPS_UI_COLOR_TEXT_DIM, UI_TEXT_ALIGN_LEFT, false, NULL);
        float dur = cur->reload.stage_duration > FPS_UI_F32_ZERO ? cur->reload.stage_duration : FPS_UI_F32_ONE;
        float prog = math_clamp_f32(cur->reload.timer / dur, FPS_UI_F32_ZERO, FPS_UI_F32_ONE);
        float bw = wr->width - (FPS_UI_RELOAD_BAR_PAD * FPS_UI_F32_TWO), by = wr->y + wr->height - FPS_UI_RELOAD_BAR_H - FPS_UI_F32_TWO;
        if (engine_result_is_ok(res)) res = add_panel(r, wr->x + FPS_UI_RELOAD_BAR_PAD, by, bw, FPS_UI_RELOAD_BAR_H, FPS_UI_COLOR_RELOAD_BG, NULL);
        if (engine_result_is_ok(res)) res = add_panel(r, wr->x + FPS_UI_RELOAD_BAR_PAD, by, bw * prog, FPS_UI_RELOAD_BAR_H, FPS_UI_COLOR_RELOAD_BAR, NULL);
        return res;
    }
    char ammo_str[FPS_UI_TEXT_BUF_SIZE] = {0};
    snprintf(ammo_str, sizeof(ammo_str), FPS_UI_FMT_AMMO, cur->current_mag, cur->reserve_ammo);
    Vec4 ac = fps_ui_feedback_is_low_ammo(cur, &w->settings, w->active_slot) ? FPS_UI_FEEDBACK_COLOR_LOW_AMMO : FPS_UI_COLOR_TEXT_DIM;
    return add_text(r, r->layout.ammo_mag_rect.x, r->layout.ammo_mag_rect.y, string_view_from_cstr(ammo_str), font, ftex, ac, UI_TEXT_ALIGN_LEFT, true, NULL);
}

static EngineResult build_tooltip_hud(FpsUiRenderer *r, const FpsInteractionTooltip *t)
{
    if (!t->is_visible || r->font_regular == NULL) return ENGINE_RESULT_OK;
    const UiRect *tr = &r->layout.tooltip_rect;
    EngineResult res = add_panel(r, tr->x, tr->y, tr->width, tr->height, FPS_UI_COLOR_PANEL_BG, NULL);
    if (engine_result_is_error(res)) return res;
    Vec4 key_col = t->is_available ? FPS_UI_COLOR_TOOLTIP_KEY : FPS_UI_COLOR_TOOLTIP_LOCKED;
    Vec4 act_col = t->is_available ? FPS_UI_COLOR_WHITE : FPS_UI_COLOR_TOOLTIP_LOCKED;
    if (t->key_label[FPS_UI_U32_ZERO] != FPS_UI_CHAR_NULL) {
        const UiRect *kr = &r->layout.tooltip_keycap_rect;
        res = add_panel(r, kr->x, kr->y, kr->width, kr->height, FPS_UI_COLOR_HEALTH_BG, NULL);
        if (engine_result_is_ok(res)) res = add_text(r, kr->x + (kr->width * FPS_UI_F32_HALF), kr->y, string_view_from_cstr(t->key_label), r->font_regular, r->font_texture_regular, key_col, UI_TEXT_ALIGN_CENTER, false, NULL);
        if (engine_result_is_error(res)) return res;
    }
    if (t->action_label[FPS_UI_U32_ZERO] != FPS_UI_CHAR_NULL) {
        const UiRect *ar = &r->layout.tooltip_action_rect;
        res = add_text(r, ar->x, ar->y, string_view_from_cstr(t->action_label), r->font_regular, r->font_texture_regular, act_col, UI_TEXT_ALIGN_LEFT, false, NULL);
    }
    return res;
}

static EngineResult build_enemy_bars_hud(FpsUiRenderer *r, const FpsHudModel *m)
{
    for (uint32_t i = FPS_UI_U32_ZERO; i < m->enemy_bar_count; ++i) {
        const FpsHudEnemyBar *b = &m->enemy_bars[i];
        if (!b->is_visible) continue;
        EngineResult res = add_panel(r, b->screen_x, b->screen_y, b->bar_width, b->bar_height, FPS_UI_COLOR_ENEMY_BG, NULL);
        if (engine_result_is_ok(res) && b->trail_width > b->fill_width) res = add_panel(r, b->screen_x, b->screen_y, b->trail_width, b->bar_height, FPS_UI_COLOR_ENEMY_TRAIL, NULL);
        if (engine_result_is_ok(res)) res = add_panel(r, b->screen_x, b->screen_y, b->fill_width, b->bar_height, FPS_UI_COLOR_ENEMY_FILL, NULL);
        if (engine_result_is_error(res)) return res;
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult fps_ui_renderer_init(
    FpsUiRenderer *r, Allocator *allocator, RhiDevice *device, const FpsUiRendererDesc *desc)
{
    if (r == NULL || allocator == NULL || device == NULL || desc == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    *r = (FpsUiRenderer){
        .allocator = allocator, .device = device, .white_texture = desc->white_texture,
        .font_texture_regular = desc->font_texture_regular, .font_texture_bold = desc->font_texture_bold,
        .sampler = desc->sampler, .pipeline = desc->pipeline,
        .font_regular = desc->font_regular, .font_bold = desc->font_bold, .i18n = desc->i18n,
        .canvas_width = desc->canvas_width > FPS_UI_F32_ZERO ? desc->canvas_width : (float)UI_DEFAULT_SCREEN_W,
        .canvas_height = desc->canvas_height > FPS_UI_F32_ZERO ? desc->canvas_height : (float)UI_DEFAULT_SCREEN_H
    };
    engine_result_ignore(fps_ui_theme_default(&r->theme));
    engine_result_ignore(fps_hud_layout_compute(&r->theme, r->canvas_width, r->canvas_height, &r->layout));
    engine_result_ignore(fps_ui_menu_init(&r->menu));
    engine_result_ignore(fps_ui_feedback_init(&r->feedback));

    EngineResult res = ui_widget_tree_init(&r->tree, allocator, desc->i18n);
    if (engine_result_is_error(res)) return res;

    UiCanvasPassDesc pdesc = {
        .pipeline = desc->pipeline, .sampler = desc->sampler, .color_target = RHI_TEXTURE_HANDLE_INVALID,
        .default_texture = desc->white_texture, .max_quads = FPS_UI_MAX_BATCH_QUADS
    };
    res = ui_canvas_pass_init(&r->canvas_pass, allocator, device, &pdesc);
    if (engine_result_is_ok(res)) res = render_queue_init(&r->queue, allocator, FPS_UI_QUEUE_CAP);
    const AssetFontAtlas *fc_font = desc->font_bold != NULL ? desc->font_bold : desc->font_regular;
    if (engine_result_is_ok(res) && fc_font != NULL) res = ui_font_cache_init(&r->font_cache, fc_font, FPS_UI_U32_ONE, FPS_UI_U32_ZERO);
    if (engine_result_is_error(res)) {
        engine_result_ignore(fps_ui_renderer_cleanup(r));
        return res;
    }
    r->is_initialized = true;
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_renderer_cleanup(FpsUiRenderer *r)
{
    if (r == NULL || r->allocator == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    engine_result_ignore(render_queue_cleanup(&r->queue));
    engine_result_ignore(ui_canvas_pass_cleanup(&r->canvas_pass));
    engine_result_ignore(ui_widget_tree_cleanup(&r->tree));
    memset(r, (int)FPS_UI_U32_ZERO, sizeof(*r));
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult fps_ui_renderer_resize(FpsUiRenderer *r, float width, float height)
{
    if (r == NULL || width <= FPS_UI_F32_ZERO || height <= FPS_UI_F32_ZERO) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    r->canvas_width = width;
    r->canvas_height = height;
    engine_result_ignore(fps_ui_menu_layout(&r->menu, width, height));
    return fps_hud_layout_compute(&r->theme, width, height, &r->layout);
}

ENGINE_NODISCARD EngineResult fps_ui_renderer_prepare(
    FpsUiRenderer *r, const FpsRenderSnapshot *snapshot, const FpsHudModel *hud_model)
{
    if (r == NULL || !r->is_initialized || snapshot == NULL || hud_model == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    engine_result_ignore(ui_widget_tree_cleanup(&r->tree));
    EngineResult res = ui_widget_tree_init(&r->tree, r->allocator, r->i18n);
    if (engine_result_is_error(res)) return res;

    engine_result_ignore(fps_ui_feedback_update(&r->feedback, snapshot, FPS_UI_FEEDBACK_F32_ZERO, snapshot->is_paused));
    float flash_a = FPS_UI_F32_ZERO;
    if (fps_ui_feedback_get_damage_flash_alpha(&r->feedback, &flash_a) == ENGINE_RESULT_OK && flash_a > FPS_UI_F32_ZERO) {
        Vec4 flash_col = FPS_UI_FEEDBACK_COLOR_DAMAGE_VIGNETTE;
        flash_col.w *= flash_a;
        engine_result_ignore(add_panel(r, FPS_UI_F32_ZERO, FPS_UI_F32_ZERO, r->canvas_width, r->canvas_height, flash_col, NULL));
    }

    res = build_crosshair(r, snapshot, hud_model);
    if (engine_result_is_ok(res)) res = build_player_hud(r, &snapshot->player);
    if (engine_result_is_ok(res)) res = build_weapon_hud(r, &snapshot->weapons);
    if (engine_result_is_ok(res)) res = build_tooltip_hud(r, &hud_model->tooltip);
    if (engine_result_is_ok(res)) res = build_enemy_bars_hud(r, hud_model);
    if (engine_result_is_error(res)) return res;

    FpsMenuScreen target_screen = snapshot->is_paused ? FPS_MENU_SCREEN_PAUSE
        : (snapshot->is_game_over ? FPS_MENU_SCREEN_GAME_OVER
        : (snapshot->is_victory ? FPS_MENU_SCREEN_VICTORY : FPS_MENU_SCREEN_NONE));
    if (r->menu.active_screen != target_screen) {
        engine_result_ignore(fps_ui_menu_set_screen(&r->menu, target_screen));
    }
    if (r->menu.active_screen != FPS_MENU_SCREEN_NONE) {
        FpsUiMenuDrawContext mctx = { r->white_texture, r->font_texture_regular, r->font_texture_bold, r->font_regular, r->font_bold, snapshot };
        res = fps_ui_menu_build_widgets(&r->menu, &r->tree, &mctx);
        if (engine_result_is_error(res)) return res;
    }
    res = ui_widget_tree_update_layout(&r->tree, r->canvas_width, r->canvas_height);
    if (engine_result_is_error(res)) return res;
    return ui_canvas_pass_submit(&r->canvas_pass, &r->tree, r->canvas_width, r->canvas_height);
}

ENGINE_NODISCARD EngineResult fps_ui_renderer_record(
    FpsUiRenderer *r, RhiCmdList *cmd_list, RhiTextureHandle color_target)
{
    if (r == NULL || !r->is_initialized || cmd_list == NULL || !rhi_texture_handle_is_valid(color_target)) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    r->canvas_pass.color_target = color_target;
    engine_result_ignore(render_queue_clear(&r->queue));
    RenderGraphContext ctx = { .device = r->device, .cmd_list = cmd_list, .queue = &r->queue };
    EngineResult res = ui_canvas_pass_prepare(&r->canvas_pass, &ctx);
    return engine_result_is_ok(res) ? ui_canvas_pass_execute(&r->canvas_pass, &ctx) : res;
}

EngineResult fps_ui_renderer_menu_nav_up(FpsUiRenderer *r) { return r != NULL ? fps_ui_menu_nav_up(&r->menu) : ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
EngineResult fps_ui_renderer_menu_nav_down(FpsUiRenderer *r) { return r != NULL ? fps_ui_menu_nav_down(&r->menu) : ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
EngineResult fps_ui_renderer_menu_activate(FpsUiRenderer *r, FpsMenuAction *act) { return r != NULL ? fps_ui_menu_activate(&r->menu, act) : ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
EngineResult fps_ui_renderer_menu_mouse_move(FpsUiRenderer *r, float mx, float my) { return r != NULL ? fps_ui_menu_on_mouse_move(&r->menu, mx, my) : ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
EngineResult fps_ui_renderer_menu_mouse_click(FpsUiRenderer *r, float mx, float my, FpsMenuAction *act) {
    if (r == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    engine_result_ignore(fps_ui_menu_on_mouse_down(&r->menu, mx, my));
    return fps_ui_menu_on_mouse_up(&r->menu, mx, my, act);
}

uint32_t fps_ui_renderer_get_draw_call_count(const FpsUiRenderer *r) { return r != NULL ? ui_canvas_pass_get_draw_call_count(&r->canvas_pass) : FPS_UI_U32_ZERO; }
uint32_t fps_ui_renderer_get_quad_count(const FpsUiRenderer *r) { return r != NULL ? ui_canvas_pass_get_quad_count(&r->canvas_pass) : FPS_UI_U32_ZERO; }