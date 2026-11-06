#include "game/fps_ui_hud_pass.h"
#include "game/fps_ui_renderer.h"
#include "game/fps_thermal_pass.h"
#include "game/fps_ui_loadout.h"
#include "game/fps_ui_minimap.h"
#include "math/scalar_ops.h"
#include "core/core_defs.h"

static EngineResult build_optics(const FpsUiHudWidgetsContext *context)
{
    FpsUiRenderer *renderer = context->renderer;
    const FpsRenderSnapshot *snapshot = context->snapshot;
    const FpsBinoculars *binoculars = &snapshot->binoculars;
    EngineResult status = fps_thermal_pass_draw_optics(renderer, renderer->canvas_width, renderer->canvas_height,
        binoculars->raise_blend, binoculars->thermal_mode);
    if (status != ENGINE_RESULT_OK) { return status; }
    const FpsHudModel *hud = context->hud_model;
    if (hud != NULL) {
        for (uint32_t i = U32_ZERO; i < hud->enemy_bar_count && status == ENGINE_RESULT_OK; i += U32_ONE) {
            const FpsHudEnemyBar *bar = &hud->enemy_bars[i];
            if (!bar->is_visible) { continue; }
            Vec2 pos = vec2_create(bar->screen_x, bar->screen_y + 20.0f);
            float hw = bar->bar_width > 0.0f ? bar->bar_width * 0.8f : 24.0f;
            float hh = hw * 1.6f;
            float intensity = (bar->health > U32_ZERO ? 0.95f : 0.40f) * binoculars->raise_blend;
            status = fps_thermal_pass_draw_heat_target(renderer, pos, hw, hh, binoculars->thermal_mode, intensity);
        }
    }
    float range_m = snapshot->focus.has_focus ? snapshot->focus.distance : 0.0f;
    FpsThermalTelemetry telemetry = {
        binoculars->zoom_factor, binoculars->core_temp_c,
        binoculars->thermal_mode, binoculars->battery_level, range_m
    };
    if (status == ENGINE_RESULT_OK) {
        status = fps_thermal_pass_draw_reticle(renderer, renderer->canvas_width, renderer->canvas_height,
            binoculars->raise_blend, &telemetry);
    }
    return status;
}

static EngineResult build_optional_widgets(const FpsUiHudWidgetsContext *context)
{
    static EngineResult (*const builders[])(const FpsUiHudWidgetsContext *) = {
        fps_ui_minimap_build, fps_ui_hud_widgets_build_enemy_bars
    };
    UiWidgetTree *tree = &context->renderer->tree;
    for (size_t index = INDEX_FIRST; index < sizeof(builders) / sizeof(builders[INDEX_FIRST]); index += INDEX_STEP) {
        uint32_t first = tree->widget_count;
        EngineResult status = builders[index](context);
        if (status == ENGINE_RESULT_ERR_CAPACITY_EXCEEDED) {
            tree->widget_count = first;
        } else if (status != ENGINE_RESULT_OK) {
            return status;
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_hud_pass_build(const FpsUiHudWidgetsContext *context)
{
    if (context == NULL || context->renderer == NULL || context->snapshot == NULL || context->hud_model == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsUiRenderer *r = context->renderer;
    const FpsRenderSnapshot *snapshot = context->snapshot;
    EngineResult res = ENGINE_RESULT_OK;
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
    if (fps_binoculars_is_active(&snapshot->binoculars)) {
        return build_optics(context);
    }
    FpsUiHudWidgetsContext hctx = *context;
    res = fps_ui_hud_widgets_build_crosshair(&hctx);
    if (engine_result_is_ok(res)) res = fps_ui_loadout_build(&hctx);
    if (engine_result_is_ok(res)) res = fps_ui_hud_widgets_build_player(&hctx);
    if (engine_result_is_ok(res)) res = fps_ui_hud_widgets_build_weapon(&hctx);
    if (engine_result_is_ok(res)) res = fps_ui_hud_widgets_build_tooltip(&hctx);
    if (engine_result_is_ok(res)) res = fps_ui_hud_widgets_build_header(&hctx);
    if (engine_result_is_error(res)) return res;
    if (r->menu.settings_view.current_settings.general.show_fps && r->font_regular != NULL) {
        if (context->delta_time > FPS_UI_F32_ZERO) { res = fps_ui_perf_overlay_update(&r->performance, context->delta_time); }
        uint32_t first = r->tree.widget_count;
        if (res == ENGINE_RESULT_OK) { res = fps_ui_perf_overlay_build_widgets(&r->performance, &r->tree,
            r->font_regular, r->font_texture_regular, r->white_texture, r->theme.text_scale, r->canvas_width); }
        for (uint32_t index = first; index < r->tree.widget_count; index += FPS_UI_U32_ONE) {
            r->tree.widgets[index].transform.rect.x = r->layout.status_rect.x;
            r->tree.widgets[index].transform.rect.y = r->layout.status_rect.y - FPS_PERF_OVERLAY_BOX_H * r->theme.text_scale - r->layout.safe_margin;
        }
    }
    return res == ENGINE_RESULT_OK ? build_optional_widgets(context) : res;
}
