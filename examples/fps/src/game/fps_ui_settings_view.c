#include "game/fps_ui_settings_view.h"
#include <stdio.h>
#include <string.h>
#include "core/core_defs.h"
#include "game/fps_control_bindings.h"
#include "game/fps_input_defs.h"
#include "game/fps_settings_store.h"

static const uint32_t k_res_w[FPS_SETTINGS_RES_COUNT] = {
    FPS_SETTINGS_RES_W_0, FPS_SETTINGS_RES_W_1, FPS_SETTINGS_RES_W_2, FPS_SETTINGS_RES_W_3
};
static const uint32_t k_res_h[FPS_SETTINGS_RES_COUNT] = {
    FPS_SETTINGS_RES_H_0, FPS_SETTINGS_RES_H_1, FPS_SETTINGS_RES_H_2, FPS_SETTINGS_RES_H_3
};

static uint32_t get_tab_row_count(FpsSettingsTab tab)
{
    if (tab == FPS_SETTINGS_TAB_GENERAL) return 3U;
    if (tab == FPS_SETTINGS_TAB_GRAPHICS) return 4U;
    if (tab == FPS_SETTINGS_TAB_AUDIO) return 4U;
    if (tab == FPS_SETTINGS_TAB_CONTROLS) return FPS_SETTINGS_VIEW_PAGE_SIZE;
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
    view->row_count = get_tab_row_count(view->active_tab);
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_settings_view_set_tab(FpsUiSettingsView *view, FpsSettingsTab tab)
{
    if (view == NULL || (uint32_t)tab >= FPS_SETTINGS_TAB_COUNT) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    view->active_tab = tab;
    view->selected_row = U32_ZERO;
    view->is_rebinding = false;
    view->row_count = get_tab_row_count(tab);
    return fps_ui_settings_view_layout(view, view->canvas_width, view->canvas_height);
}

EngineResult fps_ui_settings_view_layout(FpsUiSettingsView *view, float canvas_width, float canvas_height)
{
    if (view == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    view->canvas_width = canvas_width;
    view->canvas_height = canvas_height;
    if (canvas_width <= FLOAT_ZERO || canvas_height <= FLOAT_ZERO) return ENGINE_RESULT_OK;

    float card_w = FPS_SETTINGS_CARD_W > canvas_width ? canvas_width : FPS_SETTINGS_CARD_W;
    float card_h = FPS_SETTINGS_CARD_H > canvas_height ? canvas_height : FPS_SETTINGS_CARD_H;
    float card_x = (canvas_width - card_w) * 0.5f;
    float card_y = (canvas_height - card_h) * 0.5f;
    view->card_rect = (UiRect){ card_x, card_y, card_w, card_h };

    float tab_w = (card_w - (FPS_SETTINGS_CARD_PAD * 2.0f)) / (float)FPS_SETTINGS_TAB_COUNT;
    for (uint32_t i = U32_ZERO; i < FPS_SETTINGS_TAB_COUNT; i += U32_ONE) {
        view->tab_rects[i] = (UiRect){
            card_x + FPS_SETTINGS_CARD_PAD + ((float)i * tab_w),
            card_y + FPS_SETTINGS_CARD_PAD,
            tab_w,
            FPS_SETTINGS_TAB_H
        };
    }

    float rows_y = card_y + FPS_SETTINGS_CARD_PAD + FPS_SETTINGS_TAB_H + 16.0f;
    for (uint32_t r = U32_ZERO; r < view->row_count && r < FPS_SETTINGS_VIEW_MAX_ROWS; r += U32_ONE) {
        view->row_rects[r] = (UiRect){
            card_x + FPS_SETTINGS_CARD_PAD,
            rows_y + ((float)r * (FPS_SETTINGS_ROW_H + FPS_SETTINGS_ROW_GAP)),
            card_w - (FPS_SETTINGS_CARD_PAD * 2.0f),
            FPS_SETTINGS_ROW_H
        };
    }

    float bottom_y = card_y + card_h - FPS_SETTINGS_BOTTOM_BTN_H - FPS_SETTINGS_CARD_PAD;
    view->back_btn_rect = (UiRect){
        card_x + FPS_SETTINGS_CARD_PAD,
        bottom_y,
        FPS_SETTINGS_BOTTOM_BTN_W,
        FPS_SETTINGS_BOTTOM_BTN_H
    };
    view->apply_btn_rect = (UiRect){
        card_x + card_w - FPS_SETTINGS_CARD_PAD - FPS_SETTINGS_BOTTOM_BTN_W,
        bottom_y,
        FPS_SETTINGS_BOTTOM_BTN_W,
        FPS_SETTINGS_BOTTOM_BTN_H
    };
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_settings_view_nav_up(FpsUiSettingsView *view)
{
    if (view == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    uint32_t total = view->row_count + 2U;
    view->selected_row = (view->selected_row == U32_ZERO) ? (total - U32_ONE) : (view->selected_row - U32_ONE);
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_settings_view_nav_down(FpsUiSettingsView *view)
{
    if (view == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    uint32_t total = view->row_count + 2U;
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
    cur = next ? ((cur + U32_ONE) % 3U) : ((cur == U32_ZERO) ? 2U : (cur - U32_ONE));
    gfx->display_mode = (PlatformDisplayMode)cur;
}

static void adjust_row(FpsUiSettingsView *view, bool next)
{
    view->is_dirty = true;
    if (view->active_tab == FPS_SETTINGS_TAB_GENERAL) {
        if (view->selected_row == U32_ZERO) {
            bool is_tr = strcmp(view->draft_settings.general.locale, FPS_SETTINGS_LOCALE_TR) == (int)INDEX_FIRST;
            snprintf(view->draft_settings.general.locale, sizeof(view->draft_settings.general.locale), "%s", is_tr ? FPS_SETTINGS_LOCALE_EN : FPS_SETTINGS_LOCALE_TR);
        } else if (view->selected_row == 1U) {
            float s = view->draft_settings.general.text_scale;
            view->draft_settings.general.text_scale = next ? (s < 1.2f ? 1.25f : (s < 1.4f ? 1.50f : 1.0f)) : (s > 1.3f ? 1.25f : (s > 1.1f ? 1.0f : 1.50f));
        } else if (view->selected_row == 2U) {
            view->draft_settings.general.show_fps = !view->draft_settings.general.show_fps;
        }
    } else if (view->active_tab == FPS_SETTINGS_TAB_GRAPHICS) {
        if (view->selected_row == U32_ZERO) cycle_res(&view->draft_settings.graphics, next);
        else if (view->selected_row == 1U) cycle_display_mode(&view->draft_settings.graphics, next);
        else if (view->selected_row == 2U) view->draft_settings.graphics.vsync = !view->draft_settings.graphics.vsync;
        else if (view->selected_row == 3U) adjust_float(&view->draft_settings.graphics.fov_degrees, next ? FPS_SETTINGS_FOV_STEP : -FPS_SETTINGS_FOV_STEP, 60.0f, 110.0f);
    } else if (view->active_tab == FPS_SETTINGS_TAB_AUDIO) {
        float d = next ? FPS_SETTINGS_VOL_STEP : -FPS_SETTINGS_VOL_STEP;
        if (view->selected_row == U32_ZERO) adjust_float(&view->draft_settings.audio.master_volume, d, FLOAT_ZERO, 1.0f);
        else if (view->selected_row == 1U) adjust_float(&view->draft_settings.audio.music_volume, d, FLOAT_ZERO, 1.0f);
        else if (view->selected_row == 2U) adjust_float(&view->draft_settings.audio.sfx_volume, d, FLOAT_ZERO, 1.0f);
        else if (view->selected_row == 3U) adjust_float(&view->draft_settings.audio.ui_volume, d, FLOAT_ZERO, 1.0f);
    } else if (view->active_tab == FPS_SETTINGS_TAB_CONTROLS) {
        uint32_t max_pages = (FPS_INPUT_ACTION_COUNT + FPS_SETTINGS_VIEW_PAGE_SIZE - U32_ONE) / FPS_SETTINGS_VIEW_PAGE_SIZE;
        view->controls_page = next ? ((view->controls_page + U32_ONE) % max_pages) : ((view->controls_page == U32_ZERO) ? (max_pages - U32_ONE) : (view->controls_page - U32_ONE));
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
    } else if (view->active_tab == FPS_SETTINGS_TAB_CONTROLS) {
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
        engine_result_ignore(fps_control_bindings_save_user(map, vfs));
    }
    if (engine_result_is_ok(res)) {
        view->current_settings = view->draft_settings;
        view->is_dirty = false;
    }
    return res;
}
