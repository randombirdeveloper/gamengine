#include "game/fps_game_module.h"
#include "game/fps_game_module_bootstrap.h"
#include "game/fps_game_module_types.h"
#include "game/fps_game_events.h"
#include "game/fps_level_settings.h"
#include "game/fps_game_interpolation.h"
#include <string.h>
#include "core/core_defs.h"
#include "game/fps_audio_defs.h"
#include "platform/platform_defs.h"

void fps_game_module_set_i18n(FpsGameModule *mod, I18nContext *i18n)
{
    if (mod != NULL) { mod->i18n = i18n; }
}

static void fps_mod_shutdown_cb(void *user_data);

static EngineResult fps_mod_init_cb(void *user_data)
{
    EngineResult status = fps_game_module_bootstrap(user_data);
    if (status != ENGINE_RESULT_OK) { fps_mod_shutdown_cb(user_data); }
    return status;
}

static EngineResult fps_mod_update_cb(void *user_data, float delta_time)
{
    FpsGameModule *mod = (FpsGameModule *)user_data;
    if (mod == NULL || mod->game == NULL) {
        return ENGINE_RESULT_OK;
    }
    if (mod->i18n != NULL) {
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
    if (mod->game->is_paused || mod->game->is_game_over || mod->game->is_victory) { return ENGINE_RESULT_OK; }
    FpsGameInput input = {0};
    EngineResult r = fps_input_read(mod, delta_time, &input);
    if (r != ENGINE_RESULT_OK) { return r; }
    mod->previous_game = *mod->game;
    mod->has_previous_state = true;
    r = fps_input_apply(mod, &input);
    if (r == ENGINE_RESULT_OK) { r = fps_game_update(mod->game, &input, delta_time); }
    if (mod->view != NULL && r == ENGINE_RESULT_OK) { r = fps_view_update(mod->view, mod->game, delta_time); }
    if (mod->audio_engine != NULL) {
        uint32_t audio_events[FPS_AUDIO_EVENT_COUNT];
        size_t audio_count = SIZE_ZERO;
        if (fps_game_poll_audio_events(mod->game, audio_events, FPS_AUDIO_EVENT_COUNT, &audio_count) == ENGINE_RESULT_OK) {
            for (size_t a = SIZE_ZERO; a < audio_count; a += SIZE_ONE) {
                EngineResult audio_status = fps_game_module_play_audio(mod, audio_events[a]);
                if (r == ENGINE_RESULT_OK) { r = audio_status; }
            }
        }
    }
    return r;
}

static EngineResult fps_mod_render_cb(void *user_data)
{
    FpsGameModule *mod = (FpsGameModule *)user_data;
    if (mod == NULL || mod->game == NULL || (mod->view == NULL && mod->gpu_view == NULL)) {
        return ENGINE_RESULT_OK;
    }
    const FpsGame *render_game = fps_game_module_render_state(mod);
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
