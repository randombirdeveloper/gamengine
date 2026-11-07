#include "game/fps_ui_settings_view.h"
#include <stdio.h>
#include <string.h>
#include "core/core_defs.h"
#include "game/fps_control_bindings.h"
#include "game/fps_ui_settings_layout.h"
#include "game/fps_input_defs.h"
#include "game/fps_settings_store.h"

static const uint32_t k_res_w[FPS_SETTINGS_RES_COUNT] = {
    FPS_SETTINGS_RES_W_0, FPS_SETTINGS_RES_W_1, FPS_SETTINGS_RES_W_2, FPS_SETTINGS_RES_W_3
};
static const uint32_t k_res_h[FPS_SETTINGS_RES_COUNT] = {
    FPS_SETTINGS_RES_H_0, FPS_SETTINGS_RES_H_1, FPS_SETTINGS_RES_H_2, FPS_SETTINGS_RES_H_3
};

static uint32_t get_tab_row_count(const FpsUiSettingsView *view)
{
    FpsSettingsTab tab = view->active_tab;
    if (tab == FPS_SETTINGS_TAB_GENERAL) return FPS_SETTINGS_ROW_3;
    if (tab == FPS_SETTINGS_TAB_GRAPHICS) return FPS_SETTINGS_ROW_4;
    if (tab == FPS_SETTINGS_TAB_AUDIO) return FPS_SETTINGS_ROW_4;
    if (tab == FPS_SETTINGS_TAB_CONTROLS) {
        uint32_t offset = view->controls_page * FPS_SETTINGS_VIEW_PAGE_SIZE;
        uint32_t count = fps_control_bindings_count();
        if (offset >= count) { return U32_ZERO; }
        uint32_t remaining = count - offset;
        return remaining < FPS_SETTINGS_VIEW_PAGE_SIZE ? remaining : FPS_SETTINGS_VIEW_PAGE_SIZE;
    }
    return U32_ZERO;
}

EngineResult fps_ui_settings_view_init(FpsUiSettingsView *view, const FpsSettings *initial_settings)
{
    if (view == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    memset(view, (int)U32_ZERO, sizeof(*view));
    if (initial_settings != NULL) {
        view->current_settings = *initial_settings;
    } else {
        engine_result_ignore(fps_settings_default(&view->current_settings));
    }
    view->draft_settings = view->current_settings;
    view->active_tab = FPS_SETTINGS_TAB_GENERAL;
    view->row_count = get_tab_row_count(view);
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_settings_view_set_tab(FpsUiSettingsView *view, FpsSettingsTab tab)
{
    if (view == NULL || (uint32_t)tab >= FPS_SETTINGS_TAB_COUNT) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    view->active_tab = tab;
    view->selected_row = U32_ZERO;
    view->is_rebinding = false;
    view->is_dragging_slider = false;
    view->row_count = get_tab_row_count(view);
    return fps_ui_settings_view_layout(view, view->canvas_width, view->canvas_height);
}

EngineResult fps_ui_settings_view_layout(FpsUiSettingsView *view, float canvas_width, float canvas_height)
{
    return fps_ui_settings_layout(view, canvas_width, canvas_height);
}

EngineResult fps_ui_settings_view_nav_up(FpsUiSettingsView *view)
{
    if (view == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    uint32_t total = view->row_count + FPS_SETTINGS_EXTRA_NAV_ROWS;
    view->selected_row = (view->selected_row == U32_ZERO) ? (total - U32_ONE) : (view->selected_row - U32_ONE);
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_settings_view_nav_down(FpsUiSettingsView *view)
{
    if (view == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    uint32_t total = view->row_count + FPS_SETTINGS_EXTRA_NAV_ROWS;
    view->selected_row = (view->selected_row + U32_ONE >= total) ? U32_ZERO : (view->selected_row + U32_ONE);
    return ENGINE_RESULT_OK;
}

static void adjust_float(float *val, float delta, float min_val, float max_val)
{
    *val += delta;
    if (*val < min_val) *val = min_val;
    if (*val > max_val) *val = max_val;
}

static void cycle_res(FpsGraphicsSettings *gfx, bool next)
{
    uint32_t cur = U32_ZERO;
    for (uint32_t i = U32_ZERO; i < FPS_SETTINGS_RES_COUNT; i += U32_ONE) {
        if (gfx->width == k_res_w[i] && gfx->height == k_res_h[i]) { cur = i; break; }
    }
    cur = next ? ((cur + U32_ONE) % FPS_SETTINGS_RES_COUNT) : ((cur == U32_ZERO) ? (FPS_SETTINGS_RES_COUNT - U32_ONE) : (cur - U32_ONE));
    gfx->width = k_res_w[cur];
    gfx->height = k_res_h[cur];
}

static void cycle_display_mode(FpsGraphicsSettings *gfx, bool next)
{
    uint32_t cur = (uint32_t)gfx->display_mode;
    cur = next ? ((cur + U32_ONE) % FPS_SETTINGS_DISPLAY_MODE_COUNT) : ((cur == U32_ZERO) ? FPS_SETTINGS_DISPLAY_MODE_LAST : (cur - U32_ONE));
    gfx->display_mode = (PlatformDisplayMode)cur;
}

static void adjust_row(FpsUiSettingsView *view, bool next)
{
    if (view->active_tab != FPS_SETTINGS_TAB_CONTROLS) { view->is_dirty = true; }
    if (view->active_tab == FPS_SETTINGS_TAB_GENERAL) {
        if (view->selected_row == U32_ZERO) {
            bool is_tr = strcmp(view->draft_settings.general.locale, FPS_SETTINGS_LOCALE_TR) == (int)INDEX_FIRST;
            snprintf(view->draft_settings.general.locale, sizeof(view->draft_settings.general.locale), FPS_SETTINGS_FMT_STRING, is_tr ? FPS_SETTINGS_LOCALE_EN : FPS_SETTINGS_LOCALE_TR);
        } else if (view->selected_row == FPS_SETTINGS_ROW_1) {
            float s = view->draft_settings.general.text_scale;
            view->draft_settings.general.text_scale = next
                ? (s < FPS_SETTINGS_SCALE_THRESH_2 ? FPS_SETTINGS_SCALE_OPT_1 : (s < FPS_SETTINGS_SCALE_THRESH_4 ? FPS_SETTINGS_SCALE_OPT_2 : FPS_SETTINGS_SCALE_OPT_0))
                : (s > FPS_SETTINGS_SCALE_THRESH_3 ? FPS_SETTINGS_SCALE_OPT_1 : (s > FPS_SETTINGS_SCALE_THRESH_1 ? FPS_SETTINGS_SCALE_OPT_0 : FPS_SETTINGS_SCALE_OPT_2));
        } else if (view->selected_row == FPS_SETTINGS_ROW_2) {
            view->draft_settings.general.show_fps = !view->draft_settings.general.show_fps;
        }
    } else if (view->active_tab == FPS_SETTINGS_TAB_GRAPHICS) {
        if (view->selected_row == U32_ZERO) cycle_res(&view->draft_settings.graphics, next);
        else if (view->selected_row == FPS_SETTINGS_ROW_1) cycle_display_mode(&view->draft_settings.graphics, next);
        else if (view->selected_row == FPS_SETTINGS_ROW_2) view->draft_settings.graphics.vsync = !view->draft_settings.graphics.vsync;
        else if (view->selected_row == FPS_SETTINGS_ROW_3) adjust_float(&view->draft_settings.graphics.fov_degrees, next ? FPS_SETTINGS_FOV_STEP : -FPS_SETTINGS_FOV_STEP, FPS_SETTINGS_FOV_UI_MIN, FPS_SETTINGS_FOV_UI_MAX);
    } else if (view->active_tab == FPS_SETTINGS_TAB_AUDIO) {
        float d = next ? FPS_SETTINGS_VOL_STEP : -FPS_SETTINGS_VOL_STEP;
        if (view->selected_row == U32_ZERO) adjust_float(&view->draft_settings.audio.master_volume, d, FLOAT_ZERO, FLOAT_ONE);
        else if (view->selected_row == FPS_SETTINGS_ROW_1) adjust_float(&view->draft_settings.audio.music_volume, d, FLOAT_ZERO, FLOAT_ONE);
        else if (view->selected_row == FPS_SETTINGS_ROW_2) adjust_float(&view->draft_settings.audio.sfx_volume, d, FLOAT_ZERO, FLOAT_ONE);
        else if (view->selected_row == FPS_SETTINGS_ROW_3) adjust_float(&view->draft_settings.audio.ui_volume, d, FLOAT_ZERO, FLOAT_ONE);
    } else if (view->active_tab == FPS_SETTINGS_TAB_CONTROLS) {
        uint32_t max_pages = (FPS_INPUT_ACTION_COUNT + FPS_SETTINGS_VIEW_PAGE_SIZE - U32_ONE) / FPS_SETTINGS_VIEW_PAGE_SIZE;
        view->controls_page = next ? ((view->controls_page + U32_ONE) % max_pages) : ((view->controls_page == U32_ZERO) ? (max_pages - U32_ONE) : (view->controls_page - U32_ONE));
        view->row_count = get_tab_row_count(view);
        if (view->selected_row >= view->row_count) { view->selected_row = U32_ZERO; }
        engine_result_ignore(fps_ui_settings_view_layout(view, view->canvas_width, view->canvas_height));
    }
}

EngineResult fps_ui_settings_view_adjust_left(FpsUiSettingsView *view)
{
    if (view == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (view->selected_row < view->row_count) adjust_row(view, false);
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_settings_view_adjust_right(FpsUiSettingsView *view)
{
    if (view == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (view->selected_row < view->row_count) adjust_row(view, true);
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_settings_view_activate(FpsUiSettingsView *view, bool *out_is_apply, bool *out_is_back)
{
    if (view == NULL || out_is_apply == NULL || out_is_back == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    *out_is_apply = false;
    *out_is_back = false;
    if (view->selected_row == view->row_count) {
        *out_is_back = true;
    } else if (view->selected_row == view->row_count + U32_ONE) {
        *out_is_apply = true;
    } else if (view->selected_row >= view->row_count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    } else if (view->active_tab == FPS_SETTINGS_TAB_CONTROLS) {
        uint32_t action_index = view->controls_page * FPS_SETTINGS_VIEW_PAGE_SIZE + view->selected_row;
        if (action_index >= fps_control_bindings_count()) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
        view->is_rebinding = true;
        view->rebind_action_index = (view->controls_page * FPS_SETTINGS_VIEW_PAGE_SIZE) + view->selected_row;
    } else {
        adjust_row(view, true);
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_settings_view_on_key(FpsUiSettingsView *view, PlatformScancode scancode, InputActionMap *map)
{
    if (view == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (!view->is_rebinding || map == NULL) return ENGINE_RESULT_OK;
    if (view->rebind_action_index >= fps_control_bindings_count()) {
        view->is_rebinding = false;
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    InputBinding b = { .type = INPUT_BINDING_KEY, .code = (uint32_t)scancode };
    StringView act_name = fps_control_bindings_action_name(view->rebind_action_index);
    EngineResult res = input_action_map_rebind_action(map, act_name, &b);
    view->is_rebinding = false;
    view->is_dirty = true;
    return res;
}

EngineResult fps_ui_settings_view_apply(FpsUiSettingsView *view, const InputActionMap *map, VfsContext *vfs, const FpsSettingsApplyContext *actx)
{
    if (view == NULL || vfs == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    EngineResult res = fps_settings_store_save(&view->draft_settings, vfs);
    if (engine_result_is_ok(res) && actx != NULL) {
        res = fps_settings_apply(&view->draft_settings, actx);
    }
    if (engine_result_is_ok(res) && map != NULL) {
        res = fps_control_bindings_save_user(map, vfs);
    }
    if (engine_result_is_ok(res)) {
        view->current_settings = view->draft_settings;
        view->is_dirty = false;
    }
    return res;
}
