#include "game/fps_game_module.h"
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

void fps_game_module_play_audio(FpsGameModule *mod, uint32_t ev)
{
    if (mod == NULL || mod->audio_engine == NULL || ev == FPS_AUDIO_EVENT_NONE || ev >= FPS_AUDIO_EVENT_COUNT || mod->wav_assets[ev] == NULL) {
        return;
    }
    AssetAudioWav *w = mod->wav_assets[ev];
    float vol = FPS_VOL_NORMAL;
    engine_result_ignore(fps_audio_get_event_volume(ev, &vol));
    engine_result_ignore(audio_engine_play_2d(mod->audio_engine, w->samples_interleaved_f32, w->total_samples, AUDIO_BUS_SFX, vol, FPS_MOD_F32_ZERO, false, NULL));
}

static void load_wav_file(VfsContext *vfs, Allocator *alloc, const char *path, AssetAudioWav **out_wav)
{
    if (vfs == NULL || alloc == NULL || path == NULL || out_wav == NULL || *out_wav != NULL) {
        return;
    }
    uint8_t *bytes = NULL;
    size_t size = SIZE_ZERO;
    if (vfs_context_read_entire_file(vfs, string_view_from_cstr(path), alloc, &bytes, &size) == ENGINE_RESULT_OK) {
        engine_result_ignore(loader_audio_wav_load(alloc, bytes, size, (void **)out_wav));
        engine_result_ignore(allocator_free(alloc, bytes, size));
    }
}

static EngineResult fps_mod_init_cb(void *user_data)
{
    FpsGameModule *mod = (FpsGameModule *)user_data;
    if (mod == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (mod->game == NULL) {
        EngineResult r = fps_game_create(mod->allocator, &mod->game);
        if (r != ENGINE_RESULT_OK) {
            engine_result_ignore(fps_game_destroy(mod->game));
            mod->game = NULL;
            return r;
        }
        if (mod->vfs != NULL) {
            r = fps_level_settings_load(mod->allocator, mod->vfs, &mod->game->level_hospital);
            if (r != ENGINE_RESULT_OK) { return r; }
            mod->game->has_level_hospital = true;
            r = fps_game_restart(mod->game);
            if (r != ENGINE_RESULT_OK) { return r; }
        }
    }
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
    fps_view_set_hud_texts(mod->view, &mod->hud_texts);
    if (mod->vfs != NULL && mod->allocator != NULL) {
        for (uint32_t e = U32_ONE; e < FPS_AUDIO_EVENT_COUNT; e += U32_ONE) {
            const char *path = NULL;
            if (fps_audio_get_event_asset_path(e, &path) == ENGINE_RESULT_OK && path != NULL) {
                load_wav_file(mod->vfs, mod->allocator, path, &mod->wav_assets[e]);
            }
        }
        load_wav_file(mod->vfs, mod->allocator, FPS_WAV_AMBIENCE, &mod->ambience_wav);
    }
    if (mod->audio_engine != NULL && mod->ambience_wav != NULL && !resource_handle_is_valid(mod->ambience_voice, AUDIO_VOICE_RESOURCE_TYPE_ID)) {
        engine_result_ignore(audio_engine_play_2d(mod->audio_engine, mod->ambience_wav->samples_interleaved_f32, mod->ambience_wav->total_samples, AUDIO_BUS_SFX, FPS_VOL_QUIET, FPS_MOD_F32_ZERO, true, &mod->ambience_voice));
    }
    mod->is_initialized = true;
    mod->render_alpha = FPS_F32_ONE;
    mod->has_previous_state = false;
    return ENGINE_RESULT_OK;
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
    if (mod->game->is_paused) { return ENGINE_RESULT_OK; }
    const InputDeviceState *inp = (mod->input_mgr != NULL) ? input_manager_device_state(mod->input_mgr) : NULL;

    float fwd = FPS_MOD_F32_ZERO;
    float str = FPS_MOD_F32_ZERO;
    float yaw_delta = FPS_MOD_F32_ZERO;
    float pitch_delta = FPS_MOD_F32_ZERO;
    bool sprint = false;
    bool jump = false;
    bool fire = false;
    bool reload = false;
    uint32_t switch_slot = mod->game->weapons.active_slot;

    if (inp != NULL) {
        fwd = (inp->current_keys[PLATFORM_SCANCODE_W] ? FPS_MOD_F32_ONE : FPS_MOD_F32_ZERO) - (inp->current_keys[PLATFORM_SCANCODE_S] ? FPS_MOD_F32_ONE : FPS_MOD_F32_ZERO);
        str = (inp->current_keys[PLATFORM_SCANCODE_D] ? FPS_MOD_F32_ONE : FPS_MOD_F32_ZERO) - (inp->current_keys[PLATFORM_SCANCODE_A] ? FPS_MOD_F32_ONE : FPS_MOD_F32_ZERO);
        sprint = inp->current_keys[PLATFORM_SCANCODE_LSHIFT] || inp->current_keys[PLATFORM_SCANCODE_RSHIFT];
        jump = input_device_is_key_pressed(inp, PLATFORM_SCANCODE_SPACE);
        fire = mod->game->weapons.active_slot == FPS_WEAPON_GLOCK ?
            input_device_is_mouse_pressed(inp, PLATFORM_MOUSE_BUTTON_LEFT) : input_device_is_mouse_down(inp, PLATFORM_MOUSE_BUTTON_LEFT);
        reload = input_device_is_key_pressed(inp, PLATFORM_SCANCODE_R);

        if (inp->current_keys[PLATFORM_SCANCODE_LEFT]) { yaw_delta -= FPS_MODULE_KEY_TURN_SPEED * delta_time; }
        if (inp->current_keys[PLATFORM_SCANCODE_RIGHT]) { yaw_delta += FPS_MODULE_KEY_TURN_SPEED * delta_time; }
        if (inp->current_keys[PLATFORM_SCANCODE_UP]) { pitch_delta -= FPS_MODULE_KEY_TURN_SPEED * delta_time; }
        if (inp->current_keys[PLATFORM_SCANCODE_DOWN]) { pitch_delta += FPS_MODULE_KEY_TURN_SPEED * delta_time; }

        yaw_delta += inp->mouse_dx * FPS_MODULE_MOUSE_SENSITIVITY;
        pitch_delta += inp->mouse_dy * FPS_MODULE_MOUSE_SENSITIVITY;
    }

    mod->previous_game = *mod->game;
    mod->has_previous_state = true;
    EngineResult r = fps_game_update(mod->game, fwd, str, yaw_delta, pitch_delta, sprint, jump, fire, reload, switch_slot, delta_time);
    if (mod->view != NULL && r == ENGINE_RESULT_OK) { r = fps_view_update(mod->view, mod->game, delta_time); }
    if (mod->audio_engine != NULL) {
        uint32_t audio_events[FPS_AUDIO_EVENT_COUNT];
        size_t audio_count = SIZE_ZERO;
        if (fps_game_poll_audio_events(mod->game, audio_events, FPS_AUDIO_EVENT_COUNT, &audio_count) == ENGINE_RESULT_OK) {
            for (size_t a = SIZE_ZERO; a < audio_count; a += SIZE_ONE) {
                fps_game_module_play_audio(mod, audio_events[a]);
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
    if (mod->audio_engine != NULL && resource_handle_is_valid(mod->ambience_voice, AUDIO_VOICE_RESOURCE_TYPE_ID)) {
        audio_engine_stop(mod->audio_engine, mod->ambience_voice);
        memset(&mod->ambience_voice, BYTE_ZERO, sizeof(Handle));
    }
    if (mod->allocator != NULL) {
        for (uint32_t a = U32_ZERO; a < FPS_AUDIO_EVENT_COUNT; a += U32_ONE) {
            if (mod->wav_assets[a] != NULL) {
                engine_result_ignore(loader_audio_wav_unload(mod->allocator, mod->wav_assets[a]));
                mod->wav_assets[a] = NULL;
            }
        }
        if (mod->ambience_wav != NULL) {
            engine_result_ignore(loader_audio_wav_unload(mod->allocator, mod->ambience_wav));
            mod->ambience_wav = NULL;
        }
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
