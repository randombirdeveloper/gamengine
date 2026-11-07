#include "game/fps_game_module_bootstrap.h"
#include "game/fps_audio_playback.h"
#include "game/fps_input.h"
#include "game/fps_game_module_types.h"
#include "game/fps_hospital_props.h"
#include "game/fps_level_settings.h"
#include "game/fps_animation_presentation.h"
#include "game/fps_gpu_view_types.h"
#include "game/fps_ui_renderer.h"
#include "game/fps_save_slots.h"
#include "game/fps_settings_store.h"

static EngineResult load_animation_timing(FpsGameModule *mod)
{
    FpsAnimationPresentation *assets = NULL;
    EngineResult status = fps_animation_presentation_create(mod->allocator, mod->vfs, &assets);
    if (status == ENGINE_RESULT_OK) { status = fps_animation_presentation_timing(assets, &mod->game->animation_timing); }
    if (assets != NULL) {
        EngineResult release_status = fps_animation_presentation_destroy(assets);
        if (status == ENGINE_RESULT_OK) { status = release_status; }
    }
    mod->game->has_animation_timing = status == ENGINE_RESULT_OK;
    return status;
}

static EngineResult create_world(FpsGameModule *mod)
{
    EngineResult r = ENGINE_RESULT_OK;
    if (mod->vfs != NULL) {
        r = fps_weapon_settings_load(mod->allocator, mod->vfs, &mod->weapon_settings);
        if (r != ENGINE_RESULT_OK) { return r; }
        mod->has_weapon_settings = true;
        r = fps_interaction_tuning_load(
            mod->allocator, mod->vfs, &mod->interaction_tuning);
        if (r != ENGINE_RESULT_OK) return r;
        mod->has_interaction_tuning = true;
    }
    if (!mod->has_weapon_settings) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
    r = fps_game_create(mod->allocator, &mod->weapon_settings, &mod->game);
    if (r != ENGINE_RESULT_OK) {
        engine_result_ignore(fps_game_destroy(mod->game));
        mod->game = NULL;
        return r;
    }
    mod->game->interaction_tuning = mod->interaction_tuning;
    mod->game->has_interaction_tuning = mod->has_interaction_tuning;
    if (mod->vfs != NULL) {
        r = fps_aim_tuning_load(mod->allocator, mod->vfs, &mod->game->aim_settings);
        if (r != ENGINE_RESULT_OK) { return r; }
        mod->game->has_aim_settings = true;
        r = fps_level_settings_load(mod->allocator, mod->vfs, &mod->game->level_hospital);
        if (r != ENGINE_RESULT_OK) { return r; }
        mod->game->has_level_hospital = true;
        r = load_animation_timing(mod);
        if (r != ENGINE_RESULT_OK) { return r; }
        if (mod->ecs != NULL) {
            if (!mod->scene_types.is_registered) {
                r = fps_scene_bindings_register(mod->ecs, NULL, &mod->scene_types);
                if (r != ENGINE_RESULT_OK) { return r; }
            }
            if (mod->ecs->sparse_sets[mod->scene_types.interactable_type].dense_count == SIZE_ZERO) {
                r = fps_scene_bindings_populate_defaults(mod->ecs, &mod->scene_types, &mod->game->level_hospital);
                if (r != ENGINE_RESULT_OK) { return r; }
            }
            r = fps_scene_bindings_apply_to_hospital(mod->ecs, &mod->scene_types, &mod->game->level_hospital);
            if (r != ENGINE_RESULT_OK) { return r; }
            mod->game->waves_enabled = true;
        }
        r = fps_hospital_spawn_default_reed_walls(&mod->game->level_hospital);
        if (r != ENGINE_RESULT_OK) { return r; }
        r = fps_game_restart(mod->game);
        if (r != ENGINE_RESULT_OK) { return r; }
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_game_module_bootstrap(FpsGameModule *mod)
{
    if (mod == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    EngineResult world_status = mod->game == NULL ? create_world(mod) : ENGINE_RESULT_OK;
    if (world_status != ENGINE_RESULT_OK) { return world_status; }
    if (mod->feedback == NULL) {
        EngineResult feedback_status = ENGINE_RESULT_OK;
        if (mod->vfs != NULL) { feedback_status = fps_feedback_config_load(mod->allocator, mod->vfs, &mod->feedback_config); }
        if (feedback_status == ENGINE_RESULT_OK) { feedback_status = fps_feedback_create(mod->allocator, &mod->feedback_config, &mod->feedback); }
        if (feedback_status != ENGINE_RESULT_OK) { return feedback_status; }
        mod->feedback_session = U32_ONE;
    }
    EngineResult input_status = fps_input_initialize(mod);
    if (input_status != ENGINE_RESULT_OK) { return input_status; }
    if (mod->view == NULL && (mod->window == NULL || mod->window->render_device == NULL)) {
        uint32_t w = (mod->window != NULL && mod->window->config.width > U32_ZERO) ? mod->window->config.width : FPS_VIEW_DEFAULT_WIDTH;
        uint32_t h = (mod->window != NULL && mod->window->config.height > U32_ZERO) ? mod->window->config.height : FPS_VIEW_DEFAULT_HEIGHT;
        EngineResult r = fps_view_create(mod->allocator, w, h, &mod->view);
        if (r != ENGINE_RESULT_OK) {
            engine_result_ignore(fps_game_destroy(mod->game));
            mod->game = NULL;
            return r;
        }
    }
    if (mod->i18n != NULL) {
        bool is_tr = string_view_equals(i18n_active_locale_tag(mod->i18n), string_view_from_cstr(FPS_SETTINGS_LOCALE_TR));
        engine_result_ignore(fps_graffiti_init(&mod->game->graffiti, &mod->game->hospital, is_tr));
        EngineResult status = fps_hud_texts_refresh(mod->i18n, &mod->hud_texts);
        if (status != ENGINE_RESULT_OK) { return status; }
    } else if (mod->window != NULL && mod->window->render_device != NULL) {
        return ENGINE_RESULT_ERR_I18N_LOCALE_NOT_LOADED;
    }
    if (mod->window != NULL && mod->window->render_device != NULL && mod->vfs != NULL) {
        EngineResult status = fps_gpu_view_create(mod->allocator, mod->window->render_device, mod->vfs, &mod->gpu_view);
        if (status != ENGINE_RESULT_OK) { return status; }
    } else if (mod->view != NULL && mod->vfs != NULL) {
        fps_view_load_assets(mod->view, mod->vfs);
    }
    fps_gpu_view_set_hud_texts(mod->gpu_view, &mod->hud_texts);
    fps_gpu_view_set_input_context(mod->gpu_view, mod->input_mgr != NULL ? input_manager_action_map(mod->input_mgr) : NULL, mod->i18n);
    fps_view_set_hud_texts(mod->view, &mod->hud_texts);
    EngineResult audio_status = fps_audio_playback_load(mod);
    if (audio_status != ENGINE_RESULT_OK) { return audio_status; }
    if (mod->gpu_view != NULL && mod->gpu_view->ui_renderer != NULL && mod->window->config.focusable) {
        FpsUiMenu *menu = &mod->gpu_view->ui_renderer->menu;
        FpsSettings preferences = CORE_ZERO_INIT;
        EngineResult preference_status = fps_settings_store_load(&preferences, mod->vfs, mod->allocator);
        FpsSettingsApplyContext apply = {NULL, mod->audio_engine, mod->i18n, &mod->gpu_view->settings};
        if (preference_status == ENGINE_RESULT_OK) { preference_status = fps_settings_apply(&preferences, &apply); }
        if (preference_status == ENGINE_RESULT_OK) { preference_status = fps_ui_settings_view_init(&menu->settings_view, &preferences); }
        if (preference_status == ENGINE_RESULT_OK && mod->i18n != NULL) { preference_status = fps_hud_texts_refresh(mod->i18n, &mod->hud_texts); }
        if (preference_status != ENGINE_RESULT_OK) { return preference_status; }
        menu->prefs.text_scale = preferences.general.text_scale;
        menu->has_save = fps_save_slots_has_any(mod->vfs, mod->allocator);
        EngineResult status = fps_ui_menu_set_screen_localized(menu, FPS_MENU_SCREEN_LANDING, &mod->hud_texts);
        if (status != ENGINE_RESULT_OK) { return status; }
        mod->game->is_paused = true;
    }
    mod->is_initialized = true;
    mod->render_alpha = FPS_F32_ONE;
    mod->has_previous_state = false;
    return ENGINE_RESULT_OK;
}
