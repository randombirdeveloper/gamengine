#include "game/fps_ui_hud_pass.h"
#include "game/fps_ui_renderer.h"
#include "game/fps_ui_loadout.h"
#include "game/fps_ui_minimap.h"
#include "math/scalar_ops.h"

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
    FpsUiHudWidgetsContext hctx = *context;
    res = fps_ui_hud_widgets_build_crosshair(&hctx);
    if (engine_result_is_ok(res)) res = fps_ui_loadout_build(&hctx);
    if (engine_result_is_ok(res)) res = fps_ui_minimap_build(&hctx);
    if (engine_result_is_ok(res)) res = fps_ui_hud_widgets_build_player(&hctx);
    if (engine_result_is_ok(res)) res = fps_ui_hud_widgets_build_weapon(&hctx);
    if (engine_result_is_ok(res)) res = fps_ui_hud_widgets_build_tooltip(&hctx);
    if (engine_result_is_ok(res)) res = fps_ui_hud_widgets_build_enemy_bars(&hctx);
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
    return res;
}
