#include "game/fps_game_module.h"
#include "game/fps_game_module_presentation.h"
#include "game/fps_game_module_bootstrap.h"
#include "game/fps_game_module_types.h"
#include "game/fps_game_events.h"
#include "game/fps_hospital_props.h"
#include "game/fps_level_settings.h"
#include "game/fps_game_interpolation.h"
#include <string.h>
#include "core/core_defs.h"
#include "game/fps_audio_defs.h"
#include "game/fps_settings_defs.h"
#include "platform/platform_defs.h"

void fps_game_module_set_i18n(FpsGameModule *mod, I18nContext *i18n)
{
    if (mod != NULL) { mod->i18n = i18n; }
}

void fps_game_module_set_ecs(FpsGameModule *mod, EcsWorld *ecs)
{
    if (mod != NULL) {
        mod->ecs = ecs;
        mod->scene_types.is_registered = false;
    }
}

EngineResult fps_game_module_bind_scene_json(
    FpsGameModule *mod,
    const char *json_text,
    size_t text_length)
{
    if (mod == NULL || mod->ecs == NULL || mod->game == NULL || json_text == NULL || text_length == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!mod->scene_types.is_registered) {
        EngineResult r = fps_scene_bindings_register(mod->ecs, NULL, &mod->scene_types);
        if (r != ENGINE_RESULT_OK) { return r; }
    }
    FpsHospital prior_level = mod->game->level_hospital;
    FpsHospital prior_hospital = mod->game->hospital;
    bool prior_has_level = mod->game->has_level_hospital;
    uint32_t prior_monster_count = mod->game->monster_count;
    uint32_t prior_generation = mod->game->next_monster_generation;
    FpsHospital staging = mod->game->has_level_hospital ? mod->game->level_hospital : mod->game->hospital;
    EngineResult res = fps_scene_bindings_load_json(mod->ecs, &mod->scene_types, &staging, json_text, text_length);
    if (res == ENGINE_RESULT_OK) {
        res = fps_scene_bindings_apply_to_hospital(mod->ecs, &mod->scene_types, &staging);
    }
    if (res == ENGINE_RESULT_OK && prior_has_level && prior_level.prop_instance_count > FPS_U32_ZERO) {
        res = fps_hospital_spawn_default_reed_walls(&staging);
    }
    if (res == ENGINE_RESULT_OK) {
        mod->game->level_hospital = staging;
        mod->game->hospital = staging;
        mod->game->has_level_hospital = true;
        engine_result_ignore(fps_graffiti_init(&mod->game->graffiti, &mod->game->hospital, mod->game->graffiti.is_turkish));
        res = fps_game_spawn_monsters(mod->game);
    }
    if (res != ENGINE_RESULT_OK) {
        mod->game->level_hospital = prior_level;
        mod->game->hospital = prior_hospital;
        mod->game->has_level_hospital = prior_has_level;
        mod->game->monster_count = prior_monster_count;
        mod->game->next_monster_generation = prior_generation;
    }
    return res;
}

static void fps_mod_shutdown_cb(void *user_data);

static EngineResult fps_mod_init_cb(void *user_data)
{
    EngineResult status = fps_game_module_bootstrap(user_data);
    if (status != ENGINE_RESULT_OK) { fps_mod_shutdown_cb(user_data); }
    return status;
}

static EngineResult prepare_feedback(FpsGameModule *module)
{
    if (module->feedback_session != module->game->session_generation) {
        EngineResult status = fps_feedback_reset(module->feedback, module->game->session_generation);
        if (status != ENGINE_RESULT_OK) { return status; }
        module->feedback_session = module->game->session_generation;
    }
    if (module->game->tick == UINT64_MAX) { return ENGINE_RESULT_ERR_NUMERIC_OVERFLOW; }
    FpsFeedbackBatch batch = {module->game->tick + U64_ONE, module->game->session_generation, module->feedback_config.per_tick};
    return fps_feedback_begin(module->feedback, &batch, &module->feedback_writer);
}

static EngineResult fps_mod_update_cb(void *user_data, float delta_time)
{
    FpsGameModule *mod = (FpsGameModule *)user_data;
    if (mod == NULL || mod->game == NULL) {
        return ENGINE_RESULT_OK;
    }
    if (mod->i18n != NULL) {
        bool is_tr = string_view_equals(i18n_active_locale_tag(mod->i18n), string_view_from_cstr(FPS_SETTINGS_LOCALE_TR));
        if (mod->game->graffiti.is_turkish != is_tr) {
            engine_result_ignore(fps_graffiti_init(&mod->game->graffiti, &mod->game->hospital, is_tr));
        }
        EngineResult status = fps_hud_texts_refresh(mod->i18n, &mod->hud_texts);
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    if (mod->pending_error != ENGINE_RESULT_OK) {
        EngineResult status = mod->pending_error;
        mod->pending_error = ENGINE_RESULT_OK;
        return status;
    }
    EngineResult application_status = fps_input_application(mod);
    if (application_status != ENGINE_RESULT_OK) { return application_status; }
    if (mod->game->is_paused || mod->game->is_game_over || mod->game->is_victory) { return fps_game_module_update_terminal(mod, delta_time); }
    EngineResult feedback_status = prepare_feedback(mod);
    if (feedback_status != ENGINE_RESULT_OK) { return feedback_status; }
    FpsGameInput input = {0};
    EngineResult r = fps_input_read(mod, delta_time, &input);
    if (r != ENGINE_RESULT_OK) { return r; }
    r = fps_render_snapshot_capture(mod->game, &mod->previous_snapshot);
    if (r != ENGINE_RESULT_OK) { return r; }
    mod->has_previous_state = true;
    r = fps_input_apply(mod, &input);
    if (r == ENGINE_RESULT_OK) { r = fps_game_update(mod->game, &input, delta_time, &mod->feedback_writer); }
    if (r == ENGINE_RESULT_OK) {
        const InputActionMap *map = mod->input_mgr != NULL ? input_manager_action_map(mod->input_mgr) : NULL;
        r = fps_interaction_tooltip_format(&mod->game->interaction.current_focus, map, mod->i18n, &mod->game->interaction.tooltip);
    }
    if (r == ENGINE_RESULT_OK) { r = fps_render_snapshot_capture(mod->game, &mod->current_snapshot); }
    if (mod->view != NULL && r == ENGINE_RESULT_OK) { r = fps_view_update(mod->view, &mod->current_snapshot, delta_time); }
    if (mod->gpu_view != NULL && r == ENGINE_RESULT_OK) { r = fps_gpu_view_update_effects(mod->gpu_view, delta_time, &mod->game->hospital); }
    if (r == ENGINE_RESULT_OK) { r = fps_game_module_dispatch_feedback(mod); }
    return r;
}

static EngineResult fps_mod_render_cb(void *user_data)
{
    FpsGameModule *mod = (FpsGameModule *)user_data;
    if (mod == NULL || mod->game == NULL || (mod->view == NULL && mod->gpu_view == NULL)) {
        return ENGINE_RESULT_OK;
    }
    const FpsRenderSnapshot *render_game = fps_game_module_render_state(mod);
    if (mod->gpu_view != NULL) { return fps_gpu_view_render(mod->gpu_view, render_game); }
    return fps_view_render(mod->view, render_game, mod->window, FPS_MOD_F32_ZERO);
}

static void fps_mod_shutdown_cb(void *user_data)
{
    FpsGameModule *mod = (FpsGameModule *)user_data;
    if (mod == NULL) {
        return;
    }
    fps_audio_playback_shutdown(mod);
    if (mod->feedback != NULL) {
        engine_result_ignore(fps_feedback_destroy(mod->feedback));
        mod->feedback = NULL;
    }
    if (mod->gpu_view != NULL) {
        engine_result_ignore(fps_gpu_view_destroy(mod->gpu_view));
        mod->gpu_view = NULL;
    }
    if (mod->view != NULL) {
        engine_result_ignore(fps_view_destroy(mod->view));
        mod->view = NULL;
    }
    if (mod->game != NULL) {
        engine_result_ignore(fps_game_destroy(mod->game));
        mod->game = NULL;
    }
    mod->is_initialized = false;
}

EngineResult fps_game_module_set_audio(
    FpsGameModule *mod,
    AudioEngine *audio_engine,
    VfsContext *vfs)
{
    if (mod == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    mod->audio_engine = audio_engine;
    mod->vfs = vfs;
    return ENGINE_RESULT_OK;
}

EngineResult fps_game_module_create(
    Allocator *allocator,
    PlatformWindow *window,
    InputManager *input_mgr,
    FpsGameModule **out_mod)
{
    if (allocator == NULL || out_mod == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_mod = NULL;
    FpsGameModule *mod = NULL;
    EngineResult res = allocator_alloc_zeroed(allocator, sizeof(FpsGameModule), _Alignof(FpsGameModule), (void **)&mod);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    mod->allocator = allocator;
    mod->window = window;
    mod->input_mgr = input_mgr;
    *out_mod = mod;
    return ENGINE_RESULT_OK;
}

EngineResult fps_game_module_destroy(FpsGameModule *mod)
{
    if (mod == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Allocator *allocator = mod->allocator;
    fps_mod_shutdown_cb(mod);
    return allocator_free(allocator, mod, sizeof(FpsGameModule));
}

EngineResult fps_game_module_get_desc(
    FpsGameModule *mod,
    GameModuleDesc *out_desc)
{
    if (mod == NULL || out_desc == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    out_desc->module_name = FPS_MODULE_NAME;
    out_desc->version_major = FPS_MODULE_VERSION_MAJOR;
    out_desc->version_minor = FPS_MODULE_VERSION_MINOR;
    out_desc->user_data = mod;
    out_desc->vtable.init = fps_mod_init_cb;
    out_desc->vtable.update = fps_mod_update_cb;
    out_desc->vtable.render = fps_mod_render_cb;
    out_desc->vtable.shutdown = fps_mod_shutdown_cb;
    return ENGINE_RESULT_OK;
}

FpsGame *fps_game_module_get_game(FpsGameModule *mod) { return (mod != NULL) ? mod->game : NULL; }
FpsView *fps_game_module_get_view(FpsGameModule *mod) { return (mod != NULL) ? mod->view : NULL; }

EngineResult fps_game_module_set_weapon_settings(FpsGameModule *module, const FpsWeaponSettings *settings)
{
    if (module == NULL || module->game != NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    EngineResult status = fps_weapon_settings_validate(settings);
    if (status == ENGINE_RESULT_OK) {
        module->weapon_settings = *settings;
        module->has_weapon_settings = true;
    }
    return status;
}
