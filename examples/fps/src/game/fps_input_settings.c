#include "game/fps_input_settings.h"
#include <stdio.h>
#include "core/core_defs.h"
#include "game/fps_control_bindings.h"
#include "game/fps_game_module_types.h"
#include "game/fps_gpu_view_types.h"
#include "game/fps_ui_renderer.h"
#include "input/input_device_state.h"

static bool hit_rect(float x, float y, const UiRect *rect)
{
    return rect->width > FLOAT_ZERO && rect->height > FLOAT_ZERO &&
        x >= rect->x && x < rect->x + rect->width && y >= rect->y && y < rect->y + rect->height;
}

static EngineResult capture_binding(FpsGameModule *module, FpsUiSettingsView *view, const InputDeviceState *device)
{
    if (input_device_is_key_pressed(device, PLATFORM_SCANCODE_ESCAPE)) {
        view->is_rebinding = false;
        return ENGINE_RESULT_OK;
    }
    InputBinding binding = CORE_ZERO_INIT;
    if (!fps_control_bindings_capture(device, &binding)) { return ENGINE_RESULT_OK; }
    EngineResult status = fps_control_bindings_rebind(input_manager_action_map(module->input_mgr), view->rebind_action_index, &binding);
    if (status == ENGINE_RESULT_OK) {
        view->is_rebinding = false;
        view->is_dirty = true;
    }
    return status;
}

static EngineResult apply_settings(FpsGameModule *module, FpsUiRenderer *renderer)
{
    FpsSettingsApplyContext context = {module->window, module->audio_engine, module->i18n, &module->gpu_view->settings};
    FpsUiSettingsView *view = &renderer->menu.settings_view;
    EngineResult status = fps_ui_settings_view_apply(view, input_manager_action_map(module->input_mgr), module->vfs, &context);
    if (status != ENGINE_RESULT_OK) { return status; }
    renderer->menu.prefs.text_scale = view->current_settings.general.text_scale;
    snprintf(renderer->menu.prefs.locale, sizeof(renderer->menu.prefs.locale), FPS_MENU_FMT_STR, view->current_settings.general.locale);
    if (module->i18n != NULL) {
        status = fps_hud_texts_refresh(module->i18n, &module->hud_texts);
        if (status == ENGINE_RESULT_OK) { fps_ui_renderer_set_hud_texts(renderer, &module->hud_texts); }
    }
    return status;
}

static EngineResult leave_settings(FpsUiMenu *menu)
{
    menu->settings_view.draft_settings = menu->settings_view.current_settings;
    menu->settings_view.is_dirty = false;
    menu->settings_view.is_rebinding = false;
    FpsMenuScreen screen = menu->return_screen;
    if (screen == FPS_MENU_SCREEN_NONE || screen == FPS_MENU_SCREEN_SETTINGS) { screen = FPS_MENU_SCREEN_PAUSE; }
    return fps_ui_menu_set_screen(menu, screen);
}

static bool select_mouse_target(FpsUiSettingsView *view, const InputDeviceState *device, float x, float y)
{
    bool click = input_device_is_mouse_pressed(device, PLATFORM_MOUSE_BUTTON_LEFT);
    if (!click && device->mouse_dx == FLOAT_ZERO && device->mouse_dy == FLOAT_ZERO) { return false; }
    for (uint32_t tab = U32_ZERO; tab < FPS_SETTINGS_TAB_COUNT; tab += U32_ONE) {
        if (hit_rect(x, y, &view->tab_rects[tab])) {
            if (click) { engine_result_ignore(fps_ui_settings_view_set_tab(view, (FpsSettingsTab)tab)); }
            return false;
        }
    }
    for (uint32_t row = U32_ZERO; row < view->row_count && row < FPS_SETTINGS_VIEW_MAX_ROWS; row += U32_ONE) {
        if (hit_rect(x, y, &view->row_rects[row])) {
            view->selected_row = row;
            return click;
        }
    }
    if (hit_rect(x, y, &view->back_btn_rect)) {
        view->selected_row = view->row_count;
        return click;
    }
    if (hit_rect(x, y, &view->apply_btn_rect)) {
        view->selected_row = view->row_count + U32_ONE;
        return click;
    }
    return false;
}

static bool adjust_slider(FpsUiSettingsView *view, const InputDeviceState *device, float x, float y)
{
    bool pressed = input_device_is_mouse_pressed(device, PLATFORM_MOUSE_BUTTON_LEFT);
    bool held = input_device_is_mouse_down(device, PLATFORM_MOUSE_BUTTON_LEFT);
    if (!pressed && !held) { view->is_dragging_slider = false; return false; }
    for (uint32_t row = U32_ZERO; row < view->row_count && row < FPS_SETTINGS_VIEW_MAX_ROWS; row += U32_ONE) {
        bool audio = view->active_tab == FPS_SETTINGS_TAB_AUDIO;
        bool fov = view->active_tab == FPS_SETTINGS_TAB_GRAPHICS && row == FPS_SETTINGS_FOV_ROW;
        if (!audio && !fov) { continue; }
        UiRect rect = view->row_rects[row];
        float start = rect.x + rect.width - rect.width * FPS_SETTINGS_COLUMN_VALUE_WIDTH - FPS_SETTINGS_ROW_TEXT_INSET;
        float width = rect.width * FPS_SETTINGS_COLUMN_VALUE_WIDTH * FPS_SETTINGS_SLIDER_SPAN;
        if (width <= FLOAT_ZERO) { continue; }
        bool hit = y >= rect.y && y < rect.y + rect.height && x >= start && x <= start + width;
        if (!(view->is_dragging_slider && view->slider_row == row) && !(pressed && hit)) { continue; }
        float value = (x - start) / width;
        if (value < FPS_MENU_F32_ZERO) { value = FPS_MENU_F32_ZERO; }
        if (value > FPS_MENU_F32_ONE) { value = FPS_MENU_F32_ONE; }
        if (audio) {
            float *volumes[] = {&view->draft_settings.audio.master_volume, &view->draft_settings.audio.music_volume,
                &view->draft_settings.audio.sfx_volume, &view->draft_settings.audio.ui_volume};
            if (row < sizeof(volumes) / sizeof(volumes[INDEX_FIRST])) { *volumes[row] = value; }
        } else { view->draft_settings.graphics.fov_degrees = FPS_SETTINGS_MIN_FOV + value * (FPS_SETTINGS_MAX_FOV - FPS_SETTINGS_MIN_FOV); }
        view->selected_row = row;
        view->slider_row = row;
        view->is_dragging_slider = true;
        view->is_dirty = true;
        return true;
    }
    return false;
}

EngineResult fps_input_settings_process(FpsGameModule *module)
{
    if (module == NULL || module->gpu_view == NULL || module->gpu_view->ui_renderer == NULL || module->input_mgr == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsUiRenderer *renderer = module->gpu_view->ui_renderer;
    FpsUiMenu *menu = &renderer->menu;
    if (menu->active_screen != FPS_MENU_SCREEN_SETTINGS) { return ENGINE_RESULT_OK; }
    const InputDeviceState *device = input_manager_device_state(module->input_mgr);
    if (device == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    FpsUiSettingsView *view = &menu->settings_view;
    if (view->is_rebinding) { return capture_binding(module, view, device); }
    if (input_device_is_key_pressed(device, PLATFORM_SCANCODE_ESCAPE)) { return leave_settings(menu); }
    if (input_device_is_key_pressed(device, PLATFORM_SCANCODE_TAB)) {
        bool reverse = input_device_is_key_down(device, PLATFORM_SCANCODE_LSHIFT) || input_device_is_key_down(device, PLATFORM_SCANCODE_RSHIFT);
        uint32_t tab = ((uint32_t)view->active_tab + (reverse ? FPS_SETTINGS_TAB_COUNT - U32_ONE : U32_ONE)) % FPS_SETTINGS_TAB_COUNT;
        return fps_ui_settings_view_set_tab(view, (FpsSettingsTab)tab);
    }
    if (input_device_is_key_pressed(device, PLATFORM_SCANCODE_UP)) { engine_result_ignore(fps_ui_settings_view_nav_up(view)); }
    if (input_device_is_key_pressed(device, PLATFORM_SCANCODE_DOWN)) { engine_result_ignore(fps_ui_settings_view_nav_down(view)); }
    if (input_device_is_key_pressed(device, PLATFORM_SCANCODE_LEFT)) { engine_result_ignore(fps_ui_settings_view_adjust_left(view)); }
    if (input_device_is_key_pressed(device, PLATFORM_SCANCODE_RIGHT)) { engine_result_ignore(fps_ui_settings_view_adjust_right(view)); }
    float x = device->mouse_x;
    float y = device->mouse_y;
    if (module->window != NULL && module->window->config.width > U32_ZERO && module->window->config.height > U32_ZERO) {
        x *= renderer->canvas_width / (float)module->window->config.width;
        y *= renderer->canvas_height / (float)module->window->config.height;
    }
    if (adjust_slider(view, device, x, y)) { return ENGINE_RESULT_OK; }
    bool activate = select_mouse_target(view, device, x, y);
    if (view->active_tab == FPS_SETTINGS_TAB_CONTROLS && device->mouse_wheel_y != FLOAT_ZERO) {
        if (view->selected_row >= view->row_count) { view->selected_row = U32_ZERO; }
        if (device->mouse_wheel_y > FLOAT_ZERO) { engine_result_ignore(fps_ui_settings_view_adjust_left(view)); }
        else { engine_result_ignore(fps_ui_settings_view_adjust_right(view)); }
    }
    if (!activate && !input_device_is_key_pressed(device, PLATFORM_SCANCODE_RETURN) &&
        !input_device_is_key_pressed(device, PLATFORM_SCANCODE_SPACE)) { return ENGINE_RESULT_OK; }
    bool apply = false;
    bool back = false;
    EngineResult status = fps_ui_settings_view_activate(view, &apply, &back);
    if (status != ENGINE_RESULT_OK) { return status; }
    if (back) { return leave_settings(menu); }
    return apply ? apply_settings(module, renderer) : ENGINE_RESULT_OK;
}
