#include "game/fps_ui_renderer.h"
#include <stdio.h>
#include <string.h>
#include "game/fps_recoil.h"
#include "game/fps_weapon_defs.h"
#include "math/scalar_ops.h"

static EngineResult add_panel(
    FpsUiRenderer *r, float x, float y, float w, float h, Vec4 color, uint32_t *out_idx)
{
    UiTransform tf = {0};
    tf.rect = (UiRect){ x, y, w, h };
    tf.pivot = vec2_create(FPS_UI_F32_ZERO, FPS_UI_F32_ZERO);
    uint32_t idx = UI_WIDGET_INVALID_INDEX;
    EngineResult res = ui_widget_tree_create_panel(&r->tree, UI_WIDGET_INVALID_INDEX, &tf, color, &idx);
    if (engine_result_is_ok(res)) {
        r->tree.widgets[idx].texture = r->white_texture;
        if (out_idx != NULL) *out_idx = idx;
    }
    return res;
}

static EngineResult add_text(
    FpsUiRenderer *r, float x, float y, StringView text, const AssetFontAtlas *font,
    RhiTextureHandle font_tex, Vec4 color, UiTextAlign align, uint32_t *out_idx)
{
    UiTransform tf = {0};
    tf.rect = (UiRect){ x, y, FPS_UI_F32_ZERO, FPS_UI_F32_ZERO };
    tf.pivot = vec2_create(FPS_UI_F32_ZERO, FPS_UI_F32_ZERO);
    return ui_widget_tree_create_text_direct(
        &r->tree, UI_WIDGET_INVALID_INDEX, &tf, text, font, font_tex, color, align, out_idx);
}

static void build_crosshair(FpsUiRenderer *r, const FpsRenderSnapshot *s, const FpsHudModel *m)
{
    float cx = r->canvas_width * FPS_UI_F32_HALF, cy = r->canvas_height * FPS_UI_F32_HALF;
    float eff = fps_recoil_compute_effective_spread(
        &s->weapons.recoil, &s->weapons.settings.weapons[s->weapons.active_slot], &s->player);
    float gap = (float)fps_recoil_crosshair_gap(eff), hl = FPS_UI_CROSSHAIR_HALF_LEN;
    float th = FPS_UI_CROSSHAIR_THICK, hth = th * FPS_UI_F32_HALF;
    engine_result_ignore(add_panel(r, cx - hth, cy - gap - hl, th, hl, FPS_UI_COLOR_CROSSHAIR, NULL));
    engine_result_ignore(add_panel(r, cx - hth, cy + gap, th, hl, FPS_UI_COLOR_CROSSHAIR, NULL));
    engine_result_ignore(add_panel(r, cx - gap - hl, cy - hth, hl, th, FPS_UI_COLOR_CROSSHAIR, NULL));
    engine_result_ignore(add_panel(r, cx + gap, cy - hth, hl, th, FPS_UI_COLOR_CROSSHAIR, NULL));
    if (m->crosshair_hit_marker) {
        float ml = FPS_UI_HIT_MARKER_LEN, mo = FPS_UI_HIT_MARKER_OFFSET;
        engine_result_ignore(add_panel(r, cx - mo - ml, cy - mo - ml, ml, th, FPS_UI_COLOR_HIT_MARKER, NULL));
        engine_result_ignore(add_panel(r, cx + mo, cy - mo - ml, ml, th, FPS_UI_COLOR_HIT_MARKER, NULL));
        engine_result_ignore(add_panel(r, cx - mo - ml, cy + mo, ml, th, FPS_UI_COLOR_HIT_MARKER, NULL));
        engine_result_ignore(add_panel(r, cx + mo, cy + mo, ml, th, FPS_UI_COLOR_HIT_MARKER, NULL));
    }
}

static void build_player_hud(FpsUiRenderer *r, const FpsPlayer *p)
{
    const UiRect *sr = &r->layout.status_rect;
    engine_result_ignore(add_panel(r, sr->x, sr->y, sr->width, sr->height, FPS_UI_COLOR_PANEL_BG, NULL));

    const UiRect *hr = &r->layout.health_bar_rect;
    engine_result_ignore(add_panel(r, hr->x, hr->y, hr->width, hr->height, FPS_UI_COLOR_HEALTH_BG, NULL));

    float max_hp = p->max_health > FPS_UI_U32_ZERO ? (float)p->max_health : (float)FPS_UI_U32_HUNDRED;
    float hp_ratio = math_clamp_f32((float)p->health / max_hp, FPS_UI_F32_ZERO, FPS_UI_F32_ONE);
    Vec4 hp_col = p->health <= FPS_UI_HEALTH_LOW_THRESHOLD ? FPS_UI_COLOR_HEALTH_LOW : FPS_UI_COLOR_HEALTH_FILL;
    engine_result_ignore(add_panel(r, hr->x, hr->y, hr->width * hp_ratio, hr->height, hp_col, NULL));

    char hp_str[FPS_UI_TEXT_BUF_SIZE] = {0};
    snprintf(hp_str, sizeof(hp_str), FPS_UI_FMT_HP, p->health);
    const AssetFontAtlas *font = r->font_bold != NULL ? r->font_bold : r->font_regular;
    RhiTextureHandle ftex = rhi_texture_handle_is_valid(r->font_texture_bold) ?
        r->font_texture_bold : r->font_texture_regular;
    if (font != NULL) {
        engine_result_ignore(add_text(r, r->layout.health_num_rect.x, r->layout.health_num_rect.y,
            string_view_from_cstr(hp_str), font, ftex, FPS_UI_COLOR_WHITE, UI_TEXT_ALIGN_LEFT, NULL));
    }

    const char *st = p->stance == FPS_STANCE_CROUCH ? FPS_UI_STANCE_CROUCH :
        (p->stance == FPS_STANCE_PRONE ? FPS_UI_STANCE_PRONE : FPS_UI_STANCE_STAND);
    if (r->font_regular != NULL) {
        engine_result_ignore(add_text(r, r->layout.stance_rect.x, r->layout.stance_rect.y,
            string_view_from_cstr(st), r->font_regular, r->font_texture_regular, FPS_UI_COLOR_TEXT_DIM, UI_TEXT_ALIGN_LEFT, NULL));
    }

    char noise_str[FPS_UI_TEXT_BUF_SIZE] = {0};
    snprintf(noise_str, sizeof(noise_str), FPS_UI_FMT_NOISE, (uint32_t)p->noise_radius);
    if (r->font_regular != NULL) {
        engine_result_ignore(add_text(r, r->layout.noise_bar_rect.x, r->layout.noise_bar_rect.y,
            string_view_from_cstr(noise_str), r->font_regular, r->font_texture_regular, FPS_UI_COLOR_NOISE, UI_TEXT_ALIGN_LEFT, NULL));
    }
}

static const char *resolve_weapon_name(uint32_t slot)
{
    switch (slot) {
        case FPS_WEAPON_AK47: return FPS_UI_WEAPON_NAME_AK47;
        case FPS_WEAPON_P90: return FPS_UI_WEAPON_NAME_P90;
        case FPS_WEAPON_GLOCK: return FPS_UI_WEAPON_NAME_GLOCK;
        case FPS_WEAPON_KNIFE: return FPS_UI_WEAPON_NAME_KNIFE;
        case FPS_WEAPON_SHOTGUN: return FPS_UI_WEAPON_NAME_SHOTGUN;
        default: return FPS_UI_WEAPON_NAME_UNKNOWN;
    }
}

static void build_weapon_hud(FpsUiRenderer *r, const FpsWeaponInventory *w)
{
    const AssetFontAtlas *font = r->font_bold != NULL ? r->font_bold : r->font_regular;
    RhiTextureHandle ftex = rhi_texture_handle_is_valid(r->font_texture_bold) ?
        r->font_texture_bold : r->font_texture_regular;
    if (font == NULL) return;

    const UiRect *wr = &r->layout.weapon_rect;
    engine_result_ignore(add_panel(r, wr->x, wr->y, wr->width, wr->height, FPS_UI_COLOR_PANEL_BG, NULL));
    engine_result_ignore(add_text(r, r->layout.weapon_name_rect.x, r->layout.weapon_name_rect.y,
        string_view_from_cstr(resolve_weapon_name(w->active_slot)), font, ftex, FPS_UI_COLOR_WHITE, UI_TEXT_ALIGN_LEFT, NULL));

    const FpsWeaponSlot *cur = &w->slots[w->active_slot];
    if (w->active_slot == FPS_WEAPON_KNIFE) {
        engine_result_ignore(add_text(r, r->layout.ammo_mag_rect.x, r->layout.ammo_mag_rect.y,
            string_view_from_cstr(FPS_UI_TEXT_MELEE), font, ftex, FPS_UI_COLOR_TEXT_DIM, UI_TEXT_ALIGN_LEFT, NULL));
    } else if (cur->is_reloading) {
        engine_result_ignore(add_text(r, r->layout.ammo_mag_rect.x, r->layout.ammo_mag_rect.y,
            string_view_from_cstr(FPS_UI_TEXT_RELOADING), font, ftex, FPS_UI_COLOR_TEXT_DIM, UI_TEXT_ALIGN_LEFT, NULL));
    } else {
        char ammo_str[FPS_UI_TEXT_BUF_SIZE] = {0};
        snprintf(ammo_str, sizeof(ammo_str), FPS_UI_FMT_AMMO, cur->current_mag, cur->reserve_ammo);
        engine_result_ignore(add_text(r, r->layout.ammo_mag_rect.x, r->layout.ammo_mag_rect.y,
            string_view_from_cstr(ammo_str), font, ftex, FPS_UI_COLOR_TEXT_DIM, UI_TEXT_ALIGN_LEFT, NULL));
    }
}

static void build_tooltip_hud(FpsUiRenderer *r, const FpsInteractionTooltip *t)
{
    if (!t->is_visible || r->font_regular == NULL) return;
    const UiRect *tr = &r->layout.tooltip_rect;
    engine_result_ignore(add_panel(r, tr->x, tr->y, tr->width, tr->height, FPS_UI_COLOR_PANEL_BG, NULL));

    if (t->key_label[FPS_UI_U32_ZERO] != FPS_UI_CHAR_NULL) {
        const UiRect *kr = &r->layout.tooltip_keycap_rect;
        engine_result_ignore(add_panel(r, kr->x, kr->y, kr->width, kr->height, FPS_UI_COLOR_HEALTH_BG, NULL));
        engine_result_ignore(add_text(r, kr->x + (kr->width * FPS_UI_F32_HALF), kr->y,
            string_view_from_cstr(t->key_label), r->font_regular, r->font_texture_regular, FPS_UI_COLOR_TOOLTIP_KEY, UI_TEXT_ALIGN_CENTER, NULL));
    }

    if (t->action_label[FPS_UI_U32_ZERO] != FPS_UI_CHAR_NULL) {
        const UiRect *ar = &r->layout.tooltip_action_rect;
        engine_result_ignore(add_text(r, ar->x, ar->y,
            string_view_from_cstr(t->action_label), r->font_regular, r->font_texture_regular, FPS_UI_COLOR_WHITE, UI_TEXT_ALIGN_LEFT, NULL));
    }
}

static void build_enemy_bars_hud(FpsUiRenderer *r, const FpsHudModel *m)
{
    for (uint32_t i = FPS_UI_U32_ZERO; i < m->enemy_bar_count; ++i) {
        const FpsHudEnemyBar *b = &m->enemy_bars[i];
        if (!b->is_visible) continue;
        engine_result_ignore(add_panel(r, b->screen_x, b->screen_y, b->bar_width, b->bar_height, FPS_UI_COLOR_ENEMY_BG, NULL));
        engine_result_ignore(add_panel(r, b->screen_x, b->screen_y, b->fill_width, b->bar_height, FPS_UI_COLOR_ENEMY_FILL, NULL));
    }
}

static void build_banners_hud(FpsUiRenderer *r, const FpsRenderSnapshot *s)
{
    const AssetFontAtlas *font = r->font_bold != NULL ? r->font_bold : r->font_regular;
    RhiTextureHandle ftex = rhi_texture_handle_is_valid(r->font_texture_bold) ?
        r->font_texture_bold : r->font_texture_regular;
    if (font == NULL) return;

    float bx = (r->canvas_width - FPS_UI_BANNER_W) * FPS_UI_F32_HALF, by = FPS_UI_BANNER_Y_OFFSET;
    if (s->is_victory) {
        engine_result_ignore(add_text(r, bx, by, string_view_from_cstr(FPS_UI_TEXT_VICTORY), font, ftex, FPS_UI_COLOR_VICTORY, UI_TEXT_ALIGN_CENTER, NULL));
    } else if (s->is_game_over) {
        engine_result_ignore(add_text(r, bx, by, string_view_from_cstr(FPS_UI_TEXT_GAMEOVER), font, ftex, FPS_UI_COLOR_GAMEOVER, UI_TEXT_ALIGN_CENTER, NULL));
    } else if (s->is_paused) {
        engine_result_ignore(add_panel(r, FPS_UI_F32_ZERO, FPS_UI_F32_ZERO, r->canvas_width, r->canvas_height, FPS_UI_COLOR_DIM_OVERLAY, NULL));
        engine_result_ignore(add_text(r, bx, by, string_view_from_cstr(FPS_UI_TEXT_PAUSED), font, ftex, FPS_UI_COLOR_WHITE, UI_TEXT_ALIGN_CENTER, NULL));
    }
}

ENGINE_NODISCARD EngineResult fps_ui_renderer_init(
    FpsUiRenderer *r, Allocator *allocator, RhiDevice *device, const FpsUiRendererDesc *desc)
{
    if (r == NULL || allocator == NULL || device == NULL || desc == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(r, (int)FPS_UI_U32_ZERO, sizeof(*r));
    r->allocator = allocator;
    r->device = device;
    r->white_texture = desc->white_texture;
    r->font_texture_regular = desc->font_texture_regular;
    r->font_texture_bold = desc->font_texture_bold;
    r->sampler = desc->sampler;
    r->pipeline = desc->pipeline;
    r->font_regular = desc->font_regular;
    r->font_bold = desc->font_bold;
    r->i18n = desc->i18n;
    r->canvas_width = desc->canvas_width > FPS_UI_F32_ZERO ? desc->canvas_width : (float)UI_DEFAULT_SCREEN_W;
    r->canvas_height = desc->canvas_height > FPS_UI_F32_ZERO ? desc->canvas_height : (float)UI_DEFAULT_SCREEN_H;
    engine_result_ignore(fps_ui_theme_default(&r->theme));
    engine_result_ignore(fps_hud_layout_compute(&r->theme, r->canvas_width, r->canvas_height, &r->layout));

    EngineResult res = ui_widget_tree_init(&r->tree, allocator, desc->i18n);
    if (engine_result_is_error(res)) return res;

    UiCanvasPassDesc pdesc = {
        .pipeline = desc->pipeline, .sampler = desc->sampler,
        .color_target = RHI_TEXTURE_HANDLE_INVALID,
        .default_texture = desc->white_texture, .max_quads = FPS_UI_MAX_BATCH_QUADS
    };
    res = ui_canvas_pass_init(&r->canvas_pass, allocator, device, &pdesc);
    if (engine_result_is_error(res)) {
        engine_result_ignore(ui_widget_tree_cleanup(&r->tree));
        return res;
    }
    res = render_queue_init(&r->queue, allocator, FPS_UI_QUEUE_CAP);
    if (engine_result_is_error(res)) {
        engine_result_ignore(ui_canvas_pass_cleanup(&r->canvas_pass));
        engine_result_ignore(ui_widget_tree_cleanup(&r->tree));
        return res;
    }
    const AssetFontAtlas *fc_font = desc->font_bold != NULL ? desc->font_bold : desc->font_regular;
    if (fc_font != NULL) res = ui_font_cache_init(&r->font_cache, fc_font, FPS_UI_U32_ONE, FPS_UI_U32_ZERO);
    if (engine_result_is_error(res)) {
        engine_result_ignore(render_queue_cleanup(&r->queue));
        engine_result_ignore(ui_canvas_pass_cleanup(&r->canvas_pass));
        engine_result_ignore(ui_widget_tree_cleanup(&r->tree));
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
    if (r == NULL || width <= FPS_UI_F32_ZERO || height <= FPS_UI_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    r->canvas_width = width;
    r->canvas_height = height;
    return fps_hud_layout_compute(&r->theme, width, height, &r->layout);
}

ENGINE_NODISCARD EngineResult fps_ui_renderer_prepare(
    FpsUiRenderer *r, const FpsRenderSnapshot *snapshot, const FpsHudModel *hud_model)
{
    if (r == NULL || !r->is_initialized || snapshot == NULL || hud_model == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    engine_result_ignore(ui_widget_tree_cleanup(&r->tree));
    EngineResult res = ui_widget_tree_init(&r->tree, r->allocator, r->i18n);
    if (engine_result_is_error(res)) return res;

    build_crosshair(r, snapshot, hud_model);
    build_player_hud(r, &snapshot->player);
    build_weapon_hud(r, &snapshot->weapons);
    build_tooltip_hud(r, &hud_model->tooltip);
    build_enemy_bars_hud(r, hud_model);
    build_banners_hud(r, snapshot);

    res = ui_widget_tree_update_layout(&r->tree, r->canvas_width, r->canvas_height);
    if (engine_result_is_error(res)) return res;

    return ui_canvas_pass_submit(&r->canvas_pass, &r->tree, r->canvas_width, r->canvas_height);
}

ENGINE_NODISCARD EngineResult fps_ui_renderer_record(
    FpsUiRenderer *r, RhiCmdList *cmd_list, RhiTextureHandle color_target)
{
    if (r == NULL || !r->is_initialized || cmd_list == NULL || !rhi_texture_handle_is_valid(color_target)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    r->canvas_pass.color_target = color_target;
    engine_result_ignore(render_queue_clear(&r->queue));
    RenderGraphContext ctx = { .device = r->device, .cmd_list = cmd_list, .queue = &r->queue };
    EngineResult res = ui_canvas_pass_prepare(&r->canvas_pass, &ctx);
    return engine_result_is_ok(res) ? ui_canvas_pass_execute(&r->canvas_pass, &ctx) : res;
}

uint32_t fps_ui_renderer_get_draw_call_count(const FpsUiRenderer *r)
{
    return r != NULL ? ui_canvas_pass_get_draw_call_count(&r->canvas_pass) : FPS_UI_U32_ZERO;
}

uint32_t fps_ui_renderer_get_quad_count(const FpsUiRenderer *r)
{
    return r != NULL ? ui_canvas_pass_get_quad_count(&r->canvas_pass) : FPS_UI_U32_ZERO;
}
