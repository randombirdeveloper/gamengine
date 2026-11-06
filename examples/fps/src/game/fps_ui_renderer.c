#include "game/fps_ui_renderer.h"
#include <string.h>
#include "core/core_defs.h"
#include "game/fps_ui_hud_widgets.h"
#include "game/fps_ui_loadout.h"
#include "game/fps_ui_minimap.h"
#include "math/scalar_ops.h"
EngineResult fps_ui_renderer_add_panel(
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
EngineResult fps_ui_renderer_add_text_box(
    FpsUiRenderer *r, UiRect box, StringView text, const AssetFontAtlas *font,
    RhiTextureHandle font_tex, Vec4 color, UiTextAlign align, bool shadow, uint32_t *out_idx)
{
    if (r == NULL || font == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    float layout_sc = r->layout.scale > FPS_UI_F32_ZERO ? r->layout.scale : (r->theme.text_scale > FPS_UI_F32_ZERO ? r->theme.text_scale : FPS_UI_F32_ONE);
    float target_fs = r->theme.font_size_caption > FPS_UI_F32_ZERO ? r->theme.font_size_caption : UI_DEFAULT_FONT_SIZE;
    float atlas_fs = font->font_size > FPS_UI_F32_ZERO ? font->font_size : target_fs;
    float sc = layout_sc * (target_fs / atlas_fs);
    StringView fitted = text;
    if (box.width > FPS_UI_F32_ZERO && sc > FPS_UI_F32_ZERO) {
        const UiFontCache *cache = (font == r->font_regular) ? &r->font_cache_regular : ((font == r->font_bold) ? &r->font_cache_bold : NULL);
        EngineResult fres = ui_text_shaper_fit_single_line(font, cache, text, box.width / sc, &fitted);
        if (engine_result_is_error(fres)) return fres;
    }
    if (shadow) {
        float off = FPS_UI_FEEDBACK_SHADOW_OFFSET * layout_sc;
        UiTransform stf = { .rect = (UiRect){ box.x + off, box.y + off, box.width, box.height } };
        uint32_t s_idx = UI_WIDGET_INVALID_INDEX;
        EngineResult s_res = ui_widget_tree_create_text_direct(&r->tree, UI_WIDGET_INVALID_INDEX, &stf, fitted, font, font_tex, FPS_UI_FEEDBACK_COLOR_SHADOW, align, &s_idx);
        if (engine_result_is_error(s_res)) return s_res;
        r->tree.widgets[s_idx].is_shadow = true;
        s_res = ui_widget_tree_set_text_scale(&r->tree, s_idx, sc);
        if (engine_result_is_error(s_res)) return s_res;
    }
    UiTransform tf = { .rect = box };
    uint32_t idx = UI_WIDGET_INVALID_INDEX;
    EngineResult res = ui_widget_tree_create_text_direct(&r->tree, UI_WIDGET_INVALID_INDEX, &tf, fitted, font, font_tex, color, align, &idx);
    if (engine_result_is_ok(res)) {
        res = ui_widget_tree_set_text_scale(&r->tree, idx, sc);
        if (engine_result_is_ok(res) && out_idx != NULL) *out_idx = idx;
    }
    return res;
}
EngineResult fps_ui_renderer_add_text(
    FpsUiRenderer *r, float x, float y, StringView text, const AssetFontAtlas *font,
    RhiTextureHandle font_tex, Vec4 color, UiTextAlign align, bool shadow, uint32_t *out_idx)
{
    return fps_ui_renderer_add_text_box(r, (UiRect){ x, y, FPS_UI_F32_ZERO, FPS_UI_F32_ZERO }, text, font, font_tex, color, align, shadow, out_idx);
}

void fps_ui_renderer_resolve_font(
    const FpsUiRenderer *r, const AssetFontAtlas **out_font, RhiTextureHandle *out_tex)
{
    *out_font = r->font_bold != NULL ? r->font_bold : r->font_regular;
    *out_tex = rhi_texture_handle_is_valid(r->font_texture_bold) ? r->font_texture_bold : r->font_texture_regular;
}

void fps_ui_renderer_set_hud_texts(FpsUiRenderer *r, const FpsHudTexts *texts)
{
    if (r != NULL) {
        r->hud_texts = texts;
        r->menu.texts = texts;
    }
}

void fps_ui_renderer_set_action_map(FpsUiRenderer *r, const InputActionMap *action_map) { if (r != NULL) r->action_map = action_map; }
void fps_ui_renderer_set_vfs(FpsUiRenderer *r, VfsContext *vfs) { if (r != NULL) r->vfs = vfs; }
void fps_ui_renderer_set_frame_clock(FpsUiRenderer *r, uint64_t frame_id, float frame_delta_time)
{
    if (r != NULL) {
        r->current_frame_id = frame_id;
        r->current_frame_dt = frame_delta_time;
        r->has_frame_clock = true;
    }
}

EngineResult fps_ui_renderer_init(
    FpsUiRenderer *r, Allocator *allocator, RhiDevice *device, const FpsUiRendererDesc *desc)
{
    if (r == NULL || allocator == NULL || device == NULL || desc == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    *r = (FpsUiRenderer){
        .allocator = allocator, .device = device, .white_texture = desc->white_texture, .sampler = desc->sampler, .pipeline = desc->pipeline,
        .font_texture_regular = desc->font_texture_regular, .font_texture_bold = desc->font_texture_bold, .font_regular = desc->font_regular,
        .font_bold = desc->font_bold, .landing_bg_texture = desc->landing_bg_texture, .i18n = desc->i18n,
        .canvas_width = desc->canvas_width > FPS_UI_F32_ZERO ? desc->canvas_width : (float)UI_DEFAULT_SCREEN_W,
        .canvas_height = desc->canvas_height > FPS_UI_F32_ZERO ? desc->canvas_height : (float)UI_DEFAULT_SCREEN_H
    };
    engine_result_ignore(fps_ui_theme_default(&r->theme));
    engine_result_ignore(fps_hud_layout_compute(&r->theme, r->canvas_width, r->canvas_height, &r->layout));
    engine_result_ignore(fps_ui_menu_init(&r->menu));
    engine_result_ignore(fps_ui_feedback_init(&r->feedback));

    EngineResult res = ui_widget_tree_init(&r->tree, allocator, desc->i18n);
    if (engine_result_is_error(res)) return res;

    UiCanvasPassDesc pdesc = { .pipeline = desc->pipeline, .sampler = desc->sampler, .color_target = RHI_TEXTURE_HANDLE_INVALID, .default_texture = desc->white_texture, .max_quads = FPS_UI_MAX_BATCH_QUADS };
    res = ui_canvas_pass_init(&r->canvas_pass, allocator, device, &pdesc);
    if (engine_result_is_ok(res)) res = render_queue_init(&r->queue, allocator, FPS_UI_QUEUE_CAP);
    if (engine_result_is_ok(res) && desc->font_regular != NULL) res = ui_font_cache_init(&r->font_cache_regular, desc->font_regular, FPS_UI_U32_ONE, FPS_UI_U32_ZERO);
    if (engine_result_is_ok(res) && desc->font_bold != NULL) res = ui_font_cache_init(&r->font_cache_bold, desc->font_bold, FPS_UI_U32_ONE, FPS_UI_U32_ZERO);
    if (engine_result_is_ok(res)) {
        const UiFontCache *regular_cache = desc->font_regular != NULL ? &r->font_cache_regular : NULL;
        const UiFontCache *bold_cache = desc->font_bold != NULL ? &r->font_cache_bold : NULL;
        ui_widget_tree_set_font_caches(&r->tree, regular_cache, bold_cache);
    }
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

EngineResult fps_ui_renderer_resize(FpsUiRenderer *r, float width, float height)
{
    if (r == NULL || width <= FPS_UI_F32_ZERO || height <= FPS_UI_F32_ZERO) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    r->canvas_width = width;
    r->canvas_height = height;
    engine_result_ignore(fps_ui_menu_layout(&r->menu, width, height));
    return fps_hud_layout_compute(&r->theme, width, height, &r->layout);
}

static EngineResult sync_locale_and_layout(FpsUiRenderer *r)
{
    if (r->menu.prefs.text_scale > FPS_UI_F32_ZERO && r->theme.text_scale != r->menu.prefs.text_scale) {
        r->theme.text_scale = r->menu.prefs.text_scale;
    }
    r->feedback.reduced_motion = r->menu.prefs.reduced_motion;
    if (r->tree.i18n != r->i18n) r->tree.i18n = r->i18n;
    if (r->i18n != NULL) {
        uint32_t gen = i18n_locale_generation(r->i18n);
        if (gen != r->last_locale_gen) {
            r->last_locale_gen = gen;
            if (r->font_regular != NULL) {
                EngineResult cres = ui_font_cache_update_generation(&r->font_cache_regular, r->font_regular, FPS_UI_U32_ONE, gen);
                if (engine_result_is_error(cres)) return cres;
            }
            if (r->font_bold != NULL) {
                EngineResult cres = ui_font_cache_update_generation(&r->font_cache_bold, r->font_bold, FPS_UI_U32_ONE, gen);
                if (engine_result_is_error(cres)) return cres;
            }
        }
        if (r->hud_texts == NULL || r->hud_texts->locale_generation != gen) {
            if (fps_hud_texts_refresh(r->i18n, &r->owned_hud_texts) == ENGINE_RESULT_OK) {
                r->hud_texts = &r->owned_hud_texts;
                r->menu.texts = r->hud_texts;
            }
        }
    }
    float lw = r->canvas_width >= FPS_HUD_MIN_SCREEN_DIM ? r->canvas_width : (float)UI_DEFAULT_SCREEN_W;
    float lh = r->canvas_height >= FPS_HUD_MIN_SCREEN_DIM ? r->canvas_height : (float)UI_DEFAULT_SCREEN_H;
    EngineResult res = fps_hud_layout_compute(&r->theme, lw, lh, &r->layout);
    return engine_result_is_ok(res) ? fps_ui_menu_layout(&r->menu, lw, lh) : res;
}

EngineResult fps_ui_renderer_prepare(
    FpsUiRenderer *r, const FpsRenderSnapshot *snapshot, const FpsHudModel *hud_model, float delta_time)
{
    if (r == NULL || !r->is_initialized || snapshot == NULL || hud_model == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    EngineResult res = sync_locale_and_layout(r);
    if (engine_result_is_error(res)) return res;

    float eff_dt = delta_time;
    if (r->has_frame_clock) {
        if (r->current_frame_id != FPS_UI_U64_ZERO && r->current_frame_id == r->last_consumed_frame_id) {
            eff_dt = FPS_UI_F32_ZERO;
        } else {
            eff_dt = r->current_frame_dt;
            r->last_consumed_frame_id = r->current_frame_id;
        }
    }
    ui_widget_tree_begin_frame(&r->tree);
    res = fps_ui_feedback_update(&r->feedback, snapshot, eff_dt, snapshot->is_paused);
    if (engine_result_is_error(res)) return res;
    if (!snapshot->is_paused && !snapshot->is_game_over && !snapshot->is_victory && r->menu.active_screen == FPS_MENU_SCREEN_NONE) {
        float flash_a = FPS_UI_F32_ZERO;
        if (fps_ui_feedback_get_damage_flash_alpha(&r->feedback, &flash_a) == ENGINE_RESULT_OK && flash_a > FPS_UI_F32_ZERO) {
            Vec4 flash_col = FPS_UI_FEEDBACK_COLOR_DAMAGE_VIGNETTE;
            flash_col.w *= flash_a;
            res = fps_ui_renderer_add_panel(r, FPS_UI_F32_ZERO, FPS_UI_F32_ZERO, r->canvas_width, r->canvas_height, flash_col, NULL);
            if (engine_result_is_error(res)) return res;
        }
        if (snapshot->flash_alpha > FPS_UI_F32_ZERO) {
            Vec4 flash_col = FPS_UI_COLOR_FLASHBANG;
            flash_col.w = math_clamp_f32(snapshot->flash_alpha, FPS_UI_F32_ZERO, FPS_UI_F32_ONE);
            res = fps_ui_renderer_add_panel(r, FPS_UI_F32_ZERO, FPS_UI_F32_ZERO, r->canvas_width, r->canvas_height, flash_col, NULL);
            if (engine_result_is_error(res)) return res;
        }
        FpsUiHudWidgetsContext hctx = { .renderer = r, .snapshot = snapshot, .hud_model = hud_model, .texts = r->hud_texts, .delta_time = eff_dt };
        res = fps_ui_hud_widgets_build_crosshair(&hctx);
        if (engine_result_is_ok(res)) res = fps_ui_loadout_build(&hctx);
        if (engine_result_is_ok(res)) res = fps_ui_minimap_build(&hctx);
        if (engine_result_is_ok(res)) res = fps_ui_hud_widgets_build_player(&hctx);
        if (engine_result_is_ok(res)) res = fps_ui_hud_widgets_build_weapon(&hctx);
        if (engine_result_is_ok(res)) res = fps_ui_hud_widgets_build_tooltip(&hctx);
        if (engine_result_is_ok(res)) res = fps_ui_hud_widgets_build_enemy_bars(&hctx);
        if (engine_result_is_ok(res)) res = fps_ui_hud_widgets_build_header(&hctx);
        if (engine_result_is_error(res)) return res;

    }
    r->menu_widget_start_index = r->tree.widget_count;
    FpsMenuScreen target_screen = snapshot->is_paused ? FPS_MENU_SCREEN_PAUSE : (snapshot->is_game_over ? FPS_MENU_SCREEN_GAME_OVER : (snapshot->is_victory ? FPS_MENU_SCREEN_VICTORY : FPS_MENU_SCREEN_NONE));
    bool is_sub = (r->menu.active_screen == FPS_MENU_SCREEN_HELP || r->menu.active_screen == FPS_MENU_SCREEN_SETTINGS ||
                   r->menu.active_screen == FPS_MENU_SCREEN_LANDING || r->menu.active_screen == FPS_MENU_SCREEN_SAVE_SLOTS || r->menu.active_screen == FPS_MENU_SCREEN_SHOP);
    if (!is_sub && r->menu.active_screen != target_screen) {
        res = fps_ui_menu_set_screen_localized(&r->menu, target_screen, r->hud_texts);
        if (engine_result_is_error(res)) return res;
    }
    if (r->menu.active_screen != FPS_MENU_SCREEN_NONE) {
        FpsUiMenuDrawContext mctx = { .shop_images = r->shop_images, .white_texture = r->white_texture, .font_texture_regular = r->font_texture_regular, .font_texture_bold = r->font_texture_bold, .landing_bg_texture = r->landing_bg_texture, .font_regular = r->font_regular, .font_bold = r->font_bold, .snapshot = snapshot, .texts = r->hud_texts, .action_map = r->action_map, .i18n = r->i18n };
        res = fps_ui_menu_build_widgets(&r->menu, &r->tree, &mctx);
        if (engine_result_is_error(res)) return res;
    }
    res = ui_widget_tree_update_layout(&r->tree, r->canvas_width, r->canvas_height);
    if (engine_result_is_ok(res) && (r->tree.text_quads_count + r->tree.widget_count) > r->canvas_pass.max_quads) {
        res = ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    return engine_result_is_ok(res) ? ui_canvas_pass_submit(&r->canvas_pass, &r->tree, r->canvas_width, r->canvas_height) : res;
}

EngineResult fps_ui_renderer_record(
    FpsUiRenderer *r, RhiCmdList *cmd_list, RhiTextureHandle color_target)
{
    if (r == NULL || !r->is_initialized || cmd_list == NULL || !rhi_texture_handle_is_valid(color_target)) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    r->canvas_pass.color_target = color_target;
    engine_result_ignore(render_queue_clear(&r->queue));
    RenderGraphContext ctx = { .device = r->device, .cmd_list = cmd_list, .queue = &r->queue };
    EngineResult res = ui_canvas_pass_prepare(&r->canvas_pass, &ctx);
    return engine_result_is_ok(res) ? ui_canvas_pass_execute(&r->canvas_pass, &ctx) : res;
}

static EngineResult post_menu_action(FpsUiRenderer *r, FpsMenuAction act)
{
    if (act == FPS_MENU_ACTION_TOGGLE_LANGUAGE && r->i18n != NULL) {
        EngineResult lres = i18n_set_active_locale(r->i18n, string_view_from_cstr(r->menu.prefs.locale));
        if (engine_result_is_error(lres)) return lres;
    }
    EngineResult res = sync_locale_and_layout(r);
    if (engine_result_is_error(res)) return res;
    if (act == FPS_MENU_ACTION_TOGGLE_LANGUAGE) {
        int32_t sel = r->menu.selected_index, hov = r->menu.hovered_index;
        res = fps_ui_menu_set_screen_localized(&r->menu, r->menu.active_screen, r->hud_texts);
        r->menu.selected_index = sel;
        r->menu.hovered_index = hov;
        if (engine_result_is_error(res)) return res;
    }
    if ((act == FPS_MENU_ACTION_CYCLE_TEXT_SCALE || act == FPS_MENU_ACTION_TOGGLE_LANGUAGE) && r->vfs != NULL) {
        return fps_ui_menu_prefs_save(&r->menu.prefs, r->vfs, FPS_MENU_PREFS_URI);
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_renderer_menu_nav_up(FpsUiRenderer *r) { return r != NULL ? fps_ui_menu_nav_up(&r->menu) : ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
EngineResult fps_ui_renderer_menu_nav_down(FpsUiRenderer *r) { return r != NULL ? fps_ui_menu_nav_down(&r->menu) : ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
EngineResult fps_ui_renderer_menu_activate(FpsUiRenderer *r, FpsMenuAction *act)
{
    if (r == NULL || act == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    EngineResult res = fps_ui_menu_activate(&r->menu, act);
    return engine_result_is_ok(res) ? post_menu_action(r, *act) : res;
}
EngineResult fps_ui_renderer_menu_mouse_move(FpsUiRenderer *r, float mx, float my) { return r != NULL ? fps_ui_menu_on_mouse_move(&r->menu, mx, my) : ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
EngineResult fps_ui_renderer_menu_mouse_click(FpsUiRenderer *r, float mx, float my, FpsMenuAction *act)
{
    if (r == NULL || act == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    EngineResult res = fps_ui_menu_on_mouse_down(&r->menu, mx, my);
    if (engine_result_is_ok(res)) res = fps_ui_menu_on_mouse_up(&r->menu, mx, my, act);
    return engine_result_is_ok(res) ? post_menu_action(r, *act) : res;
}

uint32_t fps_ui_renderer_get_draw_call_count(const FpsUiRenderer *r) { return r != NULL ? ui_canvas_pass_get_draw_call_count(&r->canvas_pass) : FPS_UI_U32_ZERO; }
uint32_t fps_ui_renderer_get_quad_count(const FpsUiRenderer *r) { return r != NULL ? ui_canvas_pass_get_quad_count(&r->canvas_pass) : FPS_UI_U32_ZERO; }
uint32_t fps_ui_renderer_get_reshape_count(const FpsUiRenderer *r) { return r != NULL ? ui_widget_tree_get_last_reshape_count(&r->tree) : FPS_UI_U32_ZERO; }
uint32_t fps_ui_renderer_get_uploaded_bytes(const FpsUiRenderer *r) { return r != NULL ? ui_canvas_pass_get_uploaded_bytes(&r->canvas_pass) : FPS_UI_U32_ZERO; }
