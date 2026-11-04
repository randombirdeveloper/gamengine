#include "game/fps_ui_renderer.h"
#include <string.h>
#include "core/core_defs.h"
#include "game/fps_ui_hud_widgets.h"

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

EngineResult fps_ui_renderer_add_text(
    FpsUiRenderer *r, float x, float y, StringView text, const AssetFontAtlas *font,
    RhiTextureHandle font_tex, Vec4 color, UiTextAlign align, bool shadow, uint32_t *out_idx)
{
    float sc = r->theme.text_scale > FPS_UI_F32_ZERO ? r->theme.text_scale : FPS_UI_F32_ONE;
    if (shadow) {
        UiTransform stf = { .rect = (UiRect){ x + (FPS_UI_FEEDBACK_SHADOW_OFFSET * sc), y + (FPS_UI_FEEDBACK_SHADOW_OFFSET * sc), FPS_UI_F32_ZERO, FPS_UI_F32_ZERO } };
        uint32_t s_idx = UI_WIDGET_INVALID_INDEX;
        EngineResult s_res = ui_widget_tree_create_text_direct(&r->tree, UI_WIDGET_INVALID_INDEX, &stf, text, font, font_tex, FPS_UI_FEEDBACK_COLOR_SHADOW, align, &s_idx);
        if (engine_result_is_error(s_res)) return s_res;
        r->tree.widgets[s_idx].text_scale = sc;
    }
    UiTransform tf = { .rect = (UiRect){ x, y, FPS_UI_F32_ZERO, FPS_UI_F32_ZERO } };
    uint32_t idx = UI_WIDGET_INVALID_INDEX;
    EngineResult res = ui_widget_tree_create_text_direct(&r->tree, UI_WIDGET_INVALID_INDEX, &tf, text, font, font_tex, color, align, &idx);
    if (engine_result_is_ok(res)) {
        r->tree.widgets[idx].text_scale = sc;
        if (out_idx != NULL) *out_idx = idx;
    }
    return res;
}

void fps_ui_renderer_resolve_font(
    const FpsUiRenderer *r, const AssetFontAtlas **out_font, RhiTextureHandle *out_tex)
{
    *out_font = r->font_bold != NULL ? r->font_bold : r->font_regular;
    *out_tex = rhi_texture_handle_is_valid(r->font_texture_bold) ? r->font_texture_bold : r->font_texture_regular;
}

void fps_ui_renderer_set_hud_texts(FpsUiRenderer *renderer, const FpsHudTexts *texts)
{
    if (renderer != NULL) renderer->hud_texts = texts;
}

void fps_ui_renderer_set_action_map(FpsUiRenderer *renderer, const InputActionMap *action_map)
{
    if (renderer != NULL) renderer->action_map = action_map;
}

EngineResult fps_ui_renderer_init(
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
    if (engine_result_is_ok(res) && desc->font_regular != NULL) {
        res = ui_font_cache_init(&r->font_cache_regular, desc->font_regular, FPS_UI_U32_ONE, FPS_UI_U32_ZERO);
    }
    if (engine_result_is_ok(res) && desc->font_bold != NULL) {
        res = ui_font_cache_init(&r->font_cache_bold, desc->font_bold, FPS_UI_U32_ONE, FPS_UI_U32_ZERO);
    }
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

EngineResult fps_ui_renderer_prepare(
    FpsUiRenderer *r, const FpsRenderSnapshot *snapshot, const FpsHudModel *hud_model, float delta_time)
{
    if (r == NULL || !r->is_initialized || snapshot == NULL || hud_model == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (r->i18n != NULL) {
        uint32_t gen = i18n_locale_generation(r->i18n);
        if (gen != r->last_locale_gen) {
            r->last_locale_gen = gen;
            if (r->font_regular != NULL) {
                EngineResult cache_res = ui_font_cache_update_generation(
                    &r->font_cache_regular, r->font_regular, FPS_UI_U32_ONE, gen);
                if (engine_result_is_error(cache_res)) return cache_res;
            }
            if (r->font_bold != NULL) {
                EngineResult cache_res = ui_font_cache_update_generation(
                    &r->font_cache_bold, r->font_bold, FPS_UI_U32_ONE, gen);
                if (engine_result_is_error(cache_res)) return cache_res;
            }
            engine_result_ignore(fps_hud_layout_compute(&r->theme, r->canvas_width, r->canvas_height, &r->layout));
            engine_result_ignore(fps_ui_menu_layout(&r->menu, r->canvas_width, r->canvas_height));
        }
    }
    ui_widget_tree_clear(&r->tree);
    EngineResult res = ENGINE_RESULT_OK;

    engine_result_ignore(fps_ui_feedback_update(&r->feedback, snapshot, delta_time, snapshot->is_paused));
    float flash_a = FPS_UI_F32_ZERO;
    if (fps_ui_feedback_get_damage_flash_alpha(&r->feedback, &flash_a) == ENGINE_RESULT_OK && flash_a > FPS_UI_F32_ZERO) {
        Vec4 flash_col = FPS_UI_FEEDBACK_COLOR_DAMAGE_VIGNETTE;
        flash_col.w *= flash_a;
        engine_result_ignore(fps_ui_renderer_add_panel(r, FPS_UI_F32_ZERO, FPS_UI_F32_ZERO, r->canvas_width, r->canvas_height, flash_col, NULL));
    }

    FpsUiHudWidgetsContext hctx = {
        .renderer = r,
        .snapshot = snapshot,
        .hud_model = hud_model,
        .texts = r->hud_texts,
        .delta_time = delta_time
    };
    res = fps_ui_hud_widgets_build_crosshair(&hctx);
    if (engine_result_is_ok(res)) res = fps_ui_hud_widgets_build_player(&hctx);
    if (engine_result_is_ok(res)) res = fps_ui_hud_widgets_build_weapon(&hctx);
    if (engine_result_is_ok(res)) res = fps_ui_hud_widgets_build_tooltip(&hctx);
    if (engine_result_is_ok(res)) res = fps_ui_hud_widgets_build_enemy_bars(&hctx);
    if (engine_result_is_ok(res)) res = fps_ui_hud_widgets_build_header(&hctx);
    if (engine_result_is_error(res)) return res;

    FpsMenuScreen target_screen = snapshot->is_paused ? FPS_MENU_SCREEN_PAUSE
        : (snapshot->is_game_over ? FPS_MENU_SCREEN_GAME_OVER
        : (snapshot->is_victory ? FPS_MENU_SCREEN_VICTORY : FPS_MENU_SCREEN_NONE));
    if (r->menu.active_screen != target_screen) {
        engine_result_ignore(fps_ui_menu_set_screen(&r->menu, target_screen));
    }
    if (r->menu.active_screen != FPS_MENU_SCREEN_NONE) {
        FpsUiMenuDrawContext mctx = {
            .white_texture = r->white_texture,
            .font_texture_regular = r->font_texture_regular,
            .font_texture_bold = r->font_texture_bold,
            .font_regular = r->font_regular,
            .font_bold = r->font_bold,
            .snapshot = snapshot,
            .texts = r->hud_texts,
            .action_map = r->action_map,
            .i18n = r->i18n
        };
        res = fps_ui_menu_build_widgets(&r->menu, &r->tree, &mctx);
        if (engine_result_is_error(res)) return res;
    }
    res = ui_widget_tree_update_layout(&r->tree, r->canvas_width, r->canvas_height);
    if (engine_result_is_error(res)) return res;
    return ui_canvas_pass_submit(&r->canvas_pass, &r->tree, r->canvas_width, r->canvas_height);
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
