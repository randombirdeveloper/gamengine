#include "game/fps_input_menu.h"
#include "game/fps_input_settings.h"
#include "game/fps_settings_store.h"
#include <stdio.h>
#include <string.h>
#include "core/core_defs.h"
#include "game/fps_control_bindings.h"
#include "game/fps_control_bindings_defs.h"
#include "game/fps_game_events.h"
#include "game/fps_game_module_types.h"
#include "game/fps_gpu_view_types.h"
#include "game/fps_render_snapshot.h"
#include "game/fps_save_slots.h"
#include "game/fps_shop.h"
#include "game/fps_ui_renderer.h"
#include "input/input_device_state.h"
#include "platform/platform_defs.h"

static bool handle_control_input(FpsGameModule *module, const InputDeviceState *dev)
{
    FpsUiMenu *menu = &module->gpu_view->ui_renderer->menu;
    if (menu->active_screen != FPS_MENU_SCREEN_HELP) { return false; }
    uint32_t count = fps_control_bindings_count();
    if (menu->is_binding_capture) {
        if (input_device_is_key_pressed(dev, PLATFORM_SCANCODE_ESCAPE)) {
            menu->is_binding_capture = false;
            return true;
        }
        InputBinding binding = {0};
        if (fps_control_bindings_capture(dev, &binding)) {
            InputActionMap *map = input_manager_action_map(module->input_mgr);
            engine_result_ignore(fps_control_bindings_rebind(map, menu->control_index, &binding));
            engine_result_ignore(fps_control_bindings_save_user(map, module->vfs));
            menu->is_binding_capture = false;
        }
        return true;
    }
    if (input_device_is_key_pressed(dev, PLATFORM_SCANCODE_UP)) {
        menu->control_index = menu->control_index == U32_ZERO ? count - U32_ONE : menu->control_index - U32_ONE;
        return true;
    }
    if (input_device_is_key_pressed(dev, PLATFORM_SCANCODE_DOWN)) {
        menu->control_index = (menu->control_index + U32_ONE) % count;
        return true;
    }
    if (input_device_is_key_pressed(dev, PLATFORM_SCANCODE_LEFT)) {
        menu->control_index = menu->control_index >= FPS_CONTROLS_PAGE_SIZE ? menu->control_index - FPS_CONTROLS_PAGE_SIZE : U32_ZERO;
        return true;
    }
    if (input_device_is_key_pressed(dev, PLATFORM_SCANCODE_RIGHT)) {
        uint32_t next = menu->control_index + FPS_CONTROLS_PAGE_SIZE;
        menu->control_index = next < count ? next : count - U32_ONE;
        return true;
    }
    if (input_device_is_key_pressed(dev, PLATFORM_SCANCODE_BACKSPACE)) {
        InputActionMap *map = input_manager_action_map(module->input_mgr);
        engine_result_ignore(fps_control_bindings_reset_defaults(map, module->vfs, module->allocator));
        engine_result_ignore(fps_control_bindings_save_user(map, module->vfs));
        return true;
    }
    if (input_device_is_key_pressed(dev, PLATFORM_SCANCODE_RETURN) || input_device_is_key_pressed(dev, PLATFORM_SCANCODE_SPACE)) {
        menu->is_binding_capture = true;
        return true;
    }
    return false;
}

static void sync_loaded_game_state(FpsGameModule *module, FpsUiRenderer *uir)
{
    module->has_previous_state = false;
    engine_result_ignore(fps_render_snapshot_capture(module->game, &module->current_snapshot));
    module->previous_snapshot = module->current_snapshot;
    engine_result_ignore(fps_ui_menu_set_screen_localized(&uir->menu, FPS_MENU_SCREEN_NONE, &module->hud_texts));
    module->game->is_paused = false;
}

static void apply_slot_action(FpsGameModule *module, FpsUiRenderer *uir, FpsMenuAction act)
{
    uint32_t slot = (uint32_t)(act - FPS_MENU_ACTION_SELECT_SLOT_0);
    if (slot >= FPS_SAVE_SLOT_COUNT) { return; }
    if (uir->menu.is_saving_slots) {
        char room_buf[FPS_SAVE_SLOT_ROOM_NAME_CAPACITY] = {0};
        const char *room_name = fps_hud_room_name(module->i18n, module->game->hospital.active_room_index, room_buf, sizeof(room_buf));
        engine_result_ignore(fps_save_slots_write(module->vfs, module->allocator, slot, module->game, (uint32_t)module->game->elapsed_seconds, room_name));
        engine_result_ignore(fps_save_slots_query_all(module->vfs, module->allocator, uir->menu.slot_metas));
        engine_result_ignore(fps_ui_menu_set_screen_localized(&uir->menu, FPS_MENU_SCREEN_PAUSE, &module->hud_texts));
    } else {
        if (fps_save_slots_read(module->vfs, module->allocator, slot, module->game, NULL) == ENGINE_RESULT_OK) {
            sync_loaded_game_state(module, uir);
        }
    }
}

static void apply_menu_actions(FpsGameModule *module, FpsUiRenderer *uir, FpsMenuAction act)
{
    if (act == FPS_MENU_ACTION_OPEN_SETTINGS || act == FPS_MENU_ACTION_OPEN_HELP) {
        FpsSettings settings = uir->menu.settings_view.current_settings;
        engine_result_ignore(fps_settings_store_load(&settings, module->vfs, module->allocator));
        engine_result_ignore(fps_ui_settings_view_init(&uir->menu.settings_view, &settings));
        if (act == FPS_MENU_ACTION_OPEN_HELP) { engine_result_ignore(fps_ui_settings_view_set_tab(&uir->menu.settings_view, FPS_SETTINGS_TAB_CONTROLS)); }
        engine_result_ignore(fps_ui_settings_view_layout(&uir->menu.settings_view, uir->canvas_width, uir->canvas_height));
    } else if (act == FPS_MENU_ACTION_BACK && uir->menu.active_screen == FPS_MENU_SCREEN_NONE) {
        module->game->is_paused = false;
    } else if (act == FPS_MENU_ACTION_OPEN_LOAD_SLOTS || act == FPS_MENU_ACTION_OPEN_SAVE_SLOTS) {
        engine_result_ignore(fps_save_slots_query_all(module->vfs, module->allocator, uir->menu.slot_metas));
        engine_result_ignore(fps_ui_menu_set_screen_localized(&uir->menu, FPS_MENU_SCREEN_SAVE_SLOTS, &module->hud_texts));
    } else if (act == FPS_MENU_ACTION_RESUME) {
        engine_result_ignore(fps_game_module_apply_application_action(module, FPS_APPLICATION_PAUSE));
    } else if (act == FPS_MENU_ACTION_RESTART) {
        engine_result_ignore(fps_game_module_apply_application_action(module, FPS_APPLICATION_RESTART));
    } else if (act == FPS_MENU_ACTION_NEW_GAME) {
        engine_result_ignore(fps_game_module_apply_application_action(module, FPS_APPLICATION_RESTART));
        engine_result_ignore(fps_ui_menu_set_screen_localized(&uir->menu, FPS_MENU_SCREEN_NONE, &module->hud_texts));
        module->game->is_paused = false;
    } else if (act == FPS_MENU_ACTION_CONTINUE) {
        uint32_t latest = fps_save_slots_latest_index(module->vfs, module->allocator);
        if (latest != FPS_SAVE_SLOT_INVALID && fps_save_slots_read(module->vfs, module->allocator, latest, module->game, NULL) == ENGINE_RESULT_OK) {
            sync_loaded_game_state(module, uir);
        } else {
            engine_result_ignore(fps_ui_menu_set_screen_localized(&uir->menu, FPS_MENU_SCREEN_NONE, &module->hud_texts));
            module->game->is_paused = false;
        }
    } else if (act >= FPS_MENU_ACTION_SELECT_SLOT_0 && act <= FPS_MENU_ACTION_SELECT_SLOT_2) {
        apply_slot_action(module, uir, act);
    } else if (act >= FPS_MENU_ACTION_SHOP_BUY_BASE && act < FPS_MENU_ACTION_SHOP_BUY_BASE + FPS_SHOP_ITEM_COUNT) {
        FpsShopItemId item_id = (FpsShopItemId)(act - FPS_MENU_ACTION_SHOP_BUY_BASE);
        engine_result_ignore(fps_shop_purchase(&module->game->player, &module->game->weapons, &module->game->throwables, item_id));
        module->current_snapshot.player = module->game->player;
        module->current_snapshot.weapons = module->game->weapons;
        engine_result_ignore(fps_ui_menu_set_screen_localized(&uir->menu, FPS_MENU_SCREEN_SHOP, &module->hud_texts));
        uir->menu.selected_index = (int32_t)item_id;
    } else if (act == FPS_MENU_ACTION_EXIT_GAME) {
        if (module->window != NULL) { module->window->is_open = false; }
    } else if (act == FPS_MENU_ACTION_TOGGLE_LANGUAGE && module->i18n != NULL) {
        engine_result_ignore(fps_hud_texts_refresh(module->i18n, &module->hud_texts));
        fps_ui_renderer_set_hud_texts(uir, &module->hud_texts);
        int32_t sel = uir->menu.selected_index, hov = uir->menu.hovered_index;
        engine_result_ignore(fps_ui_menu_set_screen_localized(&uir->menu, uir->menu.active_screen, &module->hud_texts));
        uir->menu.selected_index = sel;
        uir->menu.hovered_index = hov;
        const InputActionMap *map = input_manager_action_map(module->input_mgr);
        if (fps_interaction_tooltip_format(&module->game->interaction.current_focus, map, module->i18n, &module->game->interaction.tooltip) == ENGINE_RESULT_OK) {
            module->current_snapshot.tooltip = module->game->interaction.tooltip;
            module->previous_snapshot.tooltip = module->game->interaction.tooltip;
        }
    }
}

EngineResult fps_input_menu_process(FpsGameModule *module)
{
    if (module == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (module->game == NULL || module->gpu_view == NULL || module->gpu_view->ui_renderer == NULL || module->input_mgr == NULL) return ENGINE_RESULT_OK;
    FpsUiRenderer *uir = module->gpu_view->ui_renderer;
    const InputDeviceState *dev = input_manager_device_state(module->input_mgr);
    if (dev == NULL) return ENGINE_RESULT_OK;
    if (uir->menu.active_screen == FPS_MENU_SCREEN_SETTINGS) { return fps_input_settings_process(module); }
    if (uir->menu.active_screen == FPS_MENU_SCREEN_SAVE_SLOTS && input_device_is_key_pressed(dev, PLATFORM_SCANCODE_ESCAPE)) {
        FpsMenuAction action = FPS_MENU_ACTION_NONE;
        uir->menu.selected_index = (int32_t)(uir->menu.item_count - U32_ONE);
        engine_result_ignore(fps_ui_menu_activate(&uir->menu, &action));
        return ENGINE_RESULT_OK;
    }
    if (handle_control_input(module, dev)) return ENGINE_RESULT_OK;
    if (input_manager_is_action_pressed(module->input_mgr, module->input_actions[FPS_INPUT_SHOP])) {
        if (uir->menu.active_screen == FPS_MENU_SCREEN_SHOP) {
            engine_result_ignore(fps_ui_menu_set_screen_localized(&uir->menu, FPS_MENU_SCREEN_NONE, &module->hud_texts));
            module->game->is_paused = false;
            return ENGINE_RESULT_OK;
        } else if (uir->menu.active_screen == FPS_MENU_SCREEN_NONE && !module->game->is_game_over && !module->game->is_victory) {
            engine_result_ignore(fps_ui_menu_set_screen_localized(&uir->menu, FPS_MENU_SCREEN_SHOP, &module->hud_texts));
            module->game->is_paused = true;
            return ENGINE_RESULT_OK;
        }
    }
    if (uir->menu.active_screen == FPS_MENU_SCREEN_SHOP && input_device_is_key_pressed(dev, PLATFORM_SCANCODE_ESCAPE)) {
        engine_result_ignore(fps_ui_menu_set_screen_localized(&uir->menu, FPS_MENU_SCREEN_NONE, &module->hud_texts));
        module->game->is_paused = false;
        return ENGINE_RESULT_OK;
    }

    float mx = dev->mouse_x, my = dev->mouse_y;
    if (module->window != NULL && module->window->config.width > U32_ZERO && module->window->config.height > U32_ZERO &&
        uir->canvas_width > FPS_F32_ZERO && uir->canvas_height > FPS_F32_ZERO) {
        mx *= uir->canvas_width / (float)module->window->config.width;
        my *= uir->canvas_height / (float)module->window->config.height;
    }
    if (input_device_is_key_pressed(dev, PLATFORM_SCANCODE_UP)) engine_result_ignore(fps_ui_renderer_menu_nav_up(uir));
    if (input_device_is_key_pressed(dev, PLATFORM_SCANCODE_DOWN)) engine_result_ignore(fps_ui_renderer_menu_nav_down(uir));
    if (input_device_is_key_pressed(dev, PLATFORM_SCANCODE_LEFT)) engine_result_ignore(fps_ui_menu_adjust_left(&uir->menu));
    if (input_device_is_key_pressed(dev, PLATFORM_SCANCODE_RIGHT)) engine_result_ignore(fps_ui_menu_adjust_right(&uir->menu));
    if (dev->mouse_dx != FLOAT_ZERO || dev->mouse_dy != FLOAT_ZERO) { engine_result_ignore(fps_ui_renderer_menu_mouse_move(uir, mx, my)); }

    FpsMenuAction act = FPS_MENU_ACTION_NONE;
    if (input_device_is_key_pressed(dev, PLATFORM_SCANCODE_RETURN) || input_device_is_key_pressed(dev, PLATFORM_SCANCODE_SPACE)) {
        engine_result_ignore(fps_ui_renderer_menu_activate(uir, &act));
    } else if (input_device_is_mouse_pressed(dev, PLATFORM_MOUSE_BUTTON_LEFT)) {
        engine_result_ignore(fps_ui_renderer_menu_mouse_click(uir, mx, my, &act));
    }
    apply_menu_actions(module, uir, act);
    return ENGINE_RESULT_OK;
}
