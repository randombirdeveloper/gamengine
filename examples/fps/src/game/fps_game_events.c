#include "game/fps_game_events.h"
#include <stdio.h>
#include "game/fps_game_module_types.h"
#include "game/fps_gpu_view_types.h"
#include "game/fps_ui_renderer.h"
#include "platform/platform_defs.h"
EngineResult fps_game_module_apply_application_action(FpsGameModule *mod, FpsApplicationAction action)
{
    if (mod == NULL || mod->game == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (action == FPS_APPLICATION_PAUSE) {
        if (mod->game->is_paused && mod->gpu_view != NULL && mod->gpu_view->ui_renderer != NULL &&
            mod->gpu_view->ui_renderer->menu.active_screen == FPS_MENU_SCREEN_HELP) {
            return fps_ui_menu_set_screen_localized(&mod->gpu_view->ui_renderer->menu, FPS_MENU_SCREEN_PAUSE, &mod->hud_texts);
        }
        mod->game->is_paused = !mod->game->is_paused;
        if (mod->game->is_paused) { fps_action_arbiter_cancel_all(&mod->game->interaction, &mod->game->weapons, false); }
        return ENGINE_RESULT_OK;
    }
    if (action == FPS_APPLICATION_LOCALE && mod->i18n != NULL) {
        bool turkish = string_view_equals(i18n_active_locale_tag(mod->i18n), string_view_from_cstr(FPS_HUD_LOCALE_TR));
        const char *next_loc = turkish ? FPS_HUD_LOCALE_EN : FPS_HUD_LOCALE_TR;
        EngineResult status = i18n_set_active_locale(mod->i18n, string_view_from_cstr(next_loc));
        if (status == ENGINE_RESULT_OK) { status = fps_hud_texts_refresh(mod->i18n, &mod->hud_texts); }
        if (status == ENGINE_RESULT_OK && mod->gpu_view != NULL && mod->gpu_view->ui_renderer != NULL) {
            FpsUiRenderer *uir = mod->gpu_view->ui_renderer;
            snprintf(uir->menu.prefs.locale, sizeof(uir->menu.prefs.locale), FPS_MENU_FMT_STR, next_loc);
            int32_t sel = uir->menu.selected_index, hov = uir->menu.hovered_index;
            engine_result_ignore(fps_ui_menu_set_screen_localized(&uir->menu, uir->menu.active_screen, &mod->hud_texts));
            uir->menu.selected_index = sel;
            uir->menu.hovered_index = hov;
            if (mod->vfs != NULL) { engine_result_ignore(fps_ui_menu_prefs_save(&uir->menu.prefs, mod->vfs, FPS_MENU_PREFS_URI)); }
        }
        if (status == ENGINE_RESULT_OK) {
            const InputActionMap *map = mod->input_mgr != NULL ? input_manager_action_map(mod->input_mgr) : NULL;
            status = fps_interaction_tooltip_format(&mod->game->interaction.current_focus, map, mod->i18n, &mod->game->interaction.tooltip);
            if (status == ENGINE_RESULT_OK) {
                mod->current_snapshot.tooltip = mod->game->interaction.tooltip;
                mod->previous_snapshot.tooltip = mod->game->interaction.tooltip;
            }
        }
        return status;
    }
    if (action == FPS_APPLICATION_RESTART && (mod->game->is_game_over || mod->game->is_paused || mod->game->is_victory)) {
        EngineResult status = fps_game_restart(mod->game);
        if (status != ENGINE_RESULT_OK) { return status; }
        if (mod->feedback != NULL) {
            status = fps_feedback_reset(mod->feedback, mod->game->session_generation);
            if (status != ENGINE_RESULT_OK) { return status; }
            mod->feedback_session = mod->game->session_generation;
        }
        if (mod->gpu_view != NULL) {
            status = fps_gpu_view_reset(mod->gpu_view);
            if (status != ENGINE_RESULT_OK) { return status; }
        }
        mod->has_previous_state = false;
        return ENGINE_RESULT_OK;
    }
    return ENGINE_RESULT_OK;
}

void fps_game_module_handle_key_down(FpsGameModule *mod, uint32_t scancode)
{
    if (mod == NULL || mod->game == NULL || mod->input_mgr != NULL) { return; }
    FpsApplicationAction action;
    bool application = true;
    if (scancode == PLATFORM_SCANCODE_ESCAPE) { action = FPS_APPLICATION_PAUSE; }
    else if (scancode == PLATFORM_SCANCODE_F10) { action = FPS_APPLICATION_LOCALE; }
    else if (scancode == PLATFORM_SCANCODE_R) { action = FPS_APPLICATION_RESTART; }
    else { application = false; action = FPS_APPLICATION_PAUSE; }
    if (application) {
        EngineResult status = fps_game_module_apply_application_action(mod, action);
        if (mod->pending_error == ENGINE_RESULT_OK) { mod->pending_error = status; }
        return;
    }
    if (mod->game->is_game_over || mod->game->is_paused || mod->game->is_victory) { return; }
    if (scancode == PLATFORM_SCANCODE_C || scancode == PLATFORM_SCANCODE_Z) {
        uint32_t requested = scancode == PLATFORM_SCANCODE_C ? FPS_STANCE_CROUCH : FPS_STANCE_PRONE;
        mod->pending_input.change_stance = true;
        mod->pending_input.stance = mod->game->player.stance == requested ? FPS_STANCE_STAND : requested;
    }
    if (scancode == PLATFORM_SCANCODE_1) {
        mod->pending_input.switch_slot = mod->game->weapons.loadout[FPS_LOADOUT_SLOT_PRIMARY];
    } else if (scancode == PLATFORM_SCANCODE_2) {
        mod->pending_input.switch_slot = mod->game->weapons.loadout[FPS_LOADOUT_SLOT_SECONDARY];
    } else if (scancode == PLATFORM_SCANCODE_3) {
        mod->pending_input.switch_slot = FPS_WEAPON_KNIFE;
    }
    if (scancode == PLATFORM_SCANCODE_E) { mod->pending_input.interact = true; }
    if (scancode == PLATFORM_SCANCODE_T) { mod->pending_input.throw_weapon = true; }
    if (scancode == PLATFORM_SCANCODE_V) { mod->pending_input.throw_rock = true; }
}
