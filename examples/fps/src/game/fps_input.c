#include "game/fps_input.h"
#include <math.h>
#include "config/config_parser.h"
#include "config/config_schema.h"
#include "core/core_defs.h"
#include "game/fps_aim.h"
#include "game/fps_aim_optics.h"
#include "game/fps_audio_playback.h"
#include "game/fps_control_bindings.h"
#include "game/fps_control_bindings_defs.h"
#include "game/fps_game_events.h"
#include "game/fps_game_module_types.h"
#include "game/fps_gpu_view_types.h"
#include "game/fps_ui_renderer.h"
#include "input/input_binding_loader.h"
#include "input/input_device_state.h"
#include "platform/platform_defs.h"

static EngineResult read_settings(FpsGameModule *module)
{
    if (module->vfs == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    ConfigStore *store = NULL;
    EngineResult status = config_store_create(module->allocator, &store);
    if (status != ENGINE_RESULT_OK) { return status; }
    status = config_parser_load_vfs(store, module->vfs, string_view_from_cstr(FPS_INPUT_SETTINGS_URI), module->allocator);
    static const ConfigFieldSchema schema[] = {
        {FPS_INPUT_SENSITIVITY_KEY, CONFIG_VALUE_TYPE_FLOAT64, true, FPS_INPUT_MIN_SENSITIVITY, FPS_INPUT_MAX_SENSITIVITY},
        {FPS_INPUT_TURN_KEY, CONFIG_VALUE_TYPE_FLOAT64, true, DOUBLE_ZERO, FPS_INPUT_MAX_TURN},
        {FPS_INPUT_DISTANCE_KEY, CONFIG_VALUE_TYPE_FLOAT64, true, FPS_INPUT_MIN_SENSITIVITY, FPS_INPUT_MAX_DISTANCE}
    };
    if (status == ENGINE_RESULT_OK) { status = config_schema_validate_section(store, schema, sizeof(schema) / sizeof(schema[INDEX_FIRST])); }
    double sensitivity = DOUBLE_ZERO;
    double turn = DOUBLE_ZERO;
    double distance = DOUBLE_ZERO;
    if (status == ENGINE_RESULT_OK) { status = config_store_get_float64(store, string_view_from_cstr(FPS_INPUT_SENSITIVITY_KEY), &sensitivity); }
    if (status == ENGINE_RESULT_OK) { status = config_store_get_float64(store, string_view_from_cstr(FPS_INPUT_TURN_KEY), &turn); }
    if (status == ENGINE_RESULT_OK) { status = config_store_get_float64(store, string_view_from_cstr(FPS_INPUT_DISTANCE_KEY), &distance); }
    if (status == ENGINE_RESULT_OK) {
        module->input_settings = (FpsInputSettings){(float)sensitivity, (float)turn, (float)distance};
        if (module->game != NULL) {
            module->game->interaction.config.reach_distance = (float)distance;
            double cone = DOUBLE_ZERO;
            if (config_store_get_float64(store, string_view_from_cstr(FPS_INTERACT_CFG_CONE_KEY), &cone) == ENGINE_RESULT_OK &&
                cone >= FPS_INTERACT_MIN_CONE_DEG && cone <= FPS_INTERACT_MAX_CONE_DEG) {
                module->game->interaction.config.cone_half_angle_degrees = (float)cone;
            }
            double hyst = DOUBLE_ZERO;
            if (config_store_get_float64(store, string_view_from_cstr(FPS_INTERACT_CFG_HYST_KEY), &hyst) == ENGINE_RESULT_OK &&
                hyst >= DOUBLE_ZERO && hyst <= FPS_INTERACT_MAX_HYSTERESIS) {
                module->game->interaction.config.hysteresis_margin = (float)hyst;
            }
            double linger = DOUBLE_ZERO;
            if (config_store_get_float64(store, string_view_from_cstr(FPS_INTERACT_CFG_LINGER_KEY), &linger) == ENGINE_RESULT_OK &&
                linger >= DOUBLE_ZERO && linger <= FPS_INTERACT_MAX_LINGER) {
                module->game->interaction.config.linger_seconds = (float)linger;
            }
        }
    }
    engine_result_ignore(config_store_destroy(store));
    return status;
}

EngineResult fps_input_initialize(FpsGameModule *module)
{
    if (module == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    module->input_initialized = false;
    module->pending_input = (FpsGameInput)CORE_ZERO_INIT;
    module->pending_input.switch_slot = FPS_WEAPON_COUNT;
    if (module->input_mgr == NULL) { return ENGINE_RESULT_OK; }
    EngineResult status = read_settings(module);
    static const char *const names[] = FPS_INPUT_ACTION_NAMES;
    InputActionDesc existing = {0};
    if (status == ENGINE_RESULT_OK && input_action_map_find_action(input_manager_action_map(module->input_mgr),
        string_view_from_cstr(names[INDEX_FIRST]), &existing) == ENGINE_RESULT_ERR_NOT_FOUND) {
        status = input_binding_loader_load_vfs(input_manager_action_map(module->input_mgr), module->vfs,
            string_view_from_cstr(FPS_INPUT_BINDINGS_URI), module->allocator);
    }
    if (status == ENGINE_RESULT_OK) {
        status = fps_control_bindings_load_user(input_manager_action_map(module->input_mgr), module->vfs, module->allocator);
    }
    for (uint32_t index = U32_ZERO; status == ENGINE_RESULT_OK && index < FPS_INPUT_ACTION_COUNT; index += U32_ONE) {
        InputActionDesc action = {0};
        status = input_action_map_find_action(input_manager_action_map(module->input_mgr), string_view_from_cstr(names[index]), &action);
        if (status == ENGINE_RESULT_OK) { module->input_actions[index] = action.action_id; }
    }
    module->input_initialized = status == ENGINE_RESULT_OK;
    return status;
}

static bool down(FpsGameModule *module, FpsInputAction action)
{
    return input_manager_is_action_down(module->input_mgr, module->input_actions[action]);
}

static bool pressed(FpsGameModule *module, FpsInputAction action)
{
    return input_manager_is_action_pressed(module->input_mgr, module->input_actions[action]);
}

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

static void handle_menu_input(FpsGameModule *module)
{
    module->pending_input = (FpsGameInput)CORE_ZERO_INIT;
    module->pending_input.switch_slot = FPS_WEAPON_COUNT;
    if (module->gpu_view == NULL || module->gpu_view->ui_renderer == NULL || module->input_mgr == NULL) return;
    FpsUiRenderer *uir = module->gpu_view->ui_renderer;
    const InputDeviceState *dev = input_manager_device_state(module->input_mgr);
    if (dev == NULL) return;
    if (handle_control_input(module, dev)) { return; }

    float mx = dev->mouse_x, my = dev->mouse_y;
    if (module->window != NULL && module->window->config.width > U32_ZERO && module->window->config.height > U32_ZERO &&
        uir->canvas_width > FPS_F32_ZERO && uir->canvas_height > FPS_F32_ZERO) {
        mx *= uir->canvas_width / (float)module->window->config.width;
        my *= uir->canvas_height / (float)module->window->config.height;
    }

    if (input_device_is_key_pressed(dev, PLATFORM_SCANCODE_UP)) {
        engine_result_ignore(fps_ui_renderer_menu_nav_up(uir));
    }
    if (input_device_is_key_pressed(dev, PLATFORM_SCANCODE_DOWN)) {
        engine_result_ignore(fps_ui_renderer_menu_nav_down(uir));
    }
    engine_result_ignore(fps_ui_renderer_menu_mouse_move(uir, mx, my));

    FpsMenuAction act = FPS_MENU_ACTION_NONE;
    if (input_device_is_key_pressed(dev, PLATFORM_SCANCODE_RETURN) ||
        input_device_is_key_pressed(dev, PLATFORM_SCANCODE_SPACE)) {
        engine_result_ignore(fps_ui_renderer_menu_activate(uir, &act));
    } else if (input_device_is_mouse_pressed(dev, PLATFORM_MOUSE_BUTTON_LEFT)) {
        engine_result_ignore(fps_ui_renderer_menu_mouse_click(uir, mx, my, &act));
    }

    if (act == FPS_MENU_ACTION_RESUME) {
        engine_result_ignore(fps_game_module_apply_application_action(module, FPS_APPLICATION_PAUSE));
    } else if (act == FPS_MENU_ACTION_RESTART) {
        engine_result_ignore(fps_game_module_apply_application_action(module, FPS_APPLICATION_RESTART));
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

EngineResult fps_input_application(FpsGameModule *module)
{
    if (module == NULL || module->game == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (!module->input_initialized) { return ENGINE_RESULT_OK; }
    if (module->game->is_paused || module->game->is_game_over || module->game->is_victory) {
        handle_menu_input(module);
    }
    static const FpsInputAction inputs[] = {FPS_INPUT_PAUSE, FPS_INPUT_LOCALE, FPS_INPUT_RESTART};
    static const FpsApplicationAction actions[] = {FPS_APPLICATION_PAUSE, FPS_APPLICATION_LOCALE, FPS_APPLICATION_RESTART};
    for (size_t index = INDEX_FIRST; index < sizeof(inputs) / sizeof(inputs[INDEX_FIRST]); index += INDEX_STEP) {
        if (!pressed(module, inputs[index])) { continue; }
        EngineResult status = fps_game_module_apply_application_action(module, actions[index]);
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    return ENGINE_RESULT_OK;
}

static void read_actions(FpsGameModule *module, float delta_time, FpsGameInput *input)
{
    input->move_forward = (down(module, FPS_INPUT_FORWARD) ? FPS_F32_ONE : FPS_F32_ZERO) -
        (down(module, FPS_INPUT_BACK) ? FPS_F32_ONE : FPS_F32_ZERO);
    input->move_strafe = (down(module, FPS_INPUT_RIGHT) ? FPS_F32_ONE : FPS_F32_ZERO) -
        (down(module, FPS_INPUT_LEFT) ? FPS_F32_ONE : FPS_F32_ZERO);
    input->sprint = down(module, FPS_INPUT_SPRINT) || down(module, FPS_INPUT_SPRINT_RIGHT);
    input->jump = pressed(module, FPS_INPUT_JUMP);
    input->reload = pressed(module, FPS_INPUT_RELOAD);
    input->interact = down(module, FPS_INPUT_INTERACT);
    input->throw_grenade = pressed(module, FPS_INPUT_THROW_GRENADE);
    input->throw_flash = pressed(module, FPS_INPUT_THROW_FLASH);
    input->weapon_trick = pressed(module, FPS_INPUT_WEAPON_TRICK);
    input->throw_weapon = pressed(module, FPS_INPUT_THROW_WEAPON);
    input->throw_rock = pressed(module, FPS_INPUT_THROW_ROCK);
    input->aim_held = down(module, FPS_INPUT_AIM);
    input->aim_pressed_edge = pressed(module, FPS_INPUT_AIM);
    input->zoom_cycle_edge = pressed(module, FPS_INPUT_ZOOM_CYCLE);
    input->hold_breath = down(module, FPS_INPUT_HOLD_BREATH);
    if (pressed(module, FPS_INPUT_SLOT1) && module->game != NULL) {
        input->switch_slot = module->game->weapons.loadout[FPS_LOADOUT_SLOT_PRIMARY];
    } else if (pressed(module, FPS_INPUT_SLOT2) && module->game != NULL) {
        input->switch_slot = module->game->weapons.loadout[FPS_LOADOUT_SLOT_SECONDARY];
    } else if (pressed(module, FPS_INPUT_SLOT3)) {
        input->switch_slot = FPS_WEAPON_KNIFE;
    }
    input->fire = (input->switch_slot == FPS_WEAPON_GLOCK || input->switch_slot == FPS_WEAPON_SNIPER) ? pressed(module, FPS_INPUT_FIRE) : down(module, FPS_INPUT_FIRE);
    bool crouch = pressed(module, FPS_INPUT_CROUCH);
    bool prone = pressed(module, FPS_INPUT_PRONE);
    if (crouch || prone) {
        input->change_stance = true;
        uint32_t requested = prone ? FPS_STANCE_PRONE : FPS_STANCE_CROUCH;
        input->stance = module->game->player.stance == requested ? FPS_STANCE_STAND : requested;
    }
    const InputDeviceState *device = input_manager_device_state(module->input_mgr);
    input->zoom_step = FPS_INPUT_ZOOM_STEP_NONE;
    if (device != NULL && fabsf(device->mouse_wheel_y) > FPS_INPUT_WHEEL_DEADZONE) {
        input->zoom_step = device->mouse_wheel_y > FLOAT_ZERO ? FPS_INPUT_ZOOM_STEP_IN : FPS_INPUT_ZOOM_STEP_OUT;
    }
    float look_scale = FPS_F32_ONE;
    if (module->game != NULL && module->game->weapons.aim.blend > FLOAT_ZERO) {
        FpsAimWeaponScope scope = (FpsAimWeaponScope)CORE_ZERO_INIT;
        engine_result_ignore(fps_aim_get_default_weapon_scope(module->game->weapons.active_slot, &scope));
        float mag = fps_aim_optics_magnification(&module->game->weapons.aim, &scope);
        look_scale = fps_aim_optics_look_scale(mag, scope.scope_sensitivity);
    }
    float mouse_sens = module->input_settings.mouse_sensitivity * look_scale;
    float turn = module->input_settings.turn_speed_degrees * delta_time * look_scale;
    input->look_yaw_degrees = device->mouse_dx * mouse_sens +
        (down(module, FPS_INPUT_LOOK_RIGHT) ? turn : FPS_F32_ZERO) - (down(module, FPS_INPUT_LOOK_LEFT) ? turn : FPS_F32_ZERO);
    input->look_pitch_degrees = device->mouse_dy * mouse_sens +
        (down(module, FPS_INPUT_LOOK_DOWN) ? turn : FPS_F32_ZERO) - (down(module, FPS_INPUT_LOOK_UP) ? turn : FPS_F32_ZERO);
}

EngineResult fps_input_read(FpsGameModule *module, float delta_time, FpsGameInput *out_input)
{
    if (module == NULL || module->game == NULL || out_input == NULL || !isfinite(delta_time) || delta_time <= FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_input = module->pending_input;
    if (out_input->switch_slot >= FPS_WEAPON_COUNT) { out_input->switch_slot = module->game->weapons.active_slot; }
    module->pending_input = (FpsGameInput)CORE_ZERO_INIT;
    module->pending_input.switch_slot = FPS_WEAPON_COUNT;
    if (module->input_initialized) { read_actions(module, delta_time, out_input); }
    return ENGINE_RESULT_OK;
}

EngineResult fps_input_apply(FpsGameModule *module, const FpsGameInput *input)
{
    if (module == NULL || module->game == NULL || input == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    uint32_t event = FPS_AUDIO_EVENT_NONE;
    if (input->change_stance) {
        EngineResult status = fps_player_set_stance(&module->game->player, input->stance, &event);
        if (status != ENGINE_RESULT_OK) { return status; }
        status = fps_feedback_emit_audio(&module->feedback_writer, event, module->game->player.position);
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    return ENGINE_RESULT_OK;
}
