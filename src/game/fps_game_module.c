#include "game/fps_game_module.h"
#include <string.h>
#include "assets/loader_audio_wav.h"
#include "core/core_defs.h"
#include "game/fps_audio.h"
#include "game/fps_audio_defs.h"
#include "memory/memory_defs.h"

struct FpsGameModule {
    Allocator *allocator;
    PlatformWindow *window;
    InputManager *input_mgr;
    AudioEngine *audio_engine;
    VfsContext *vfs;
    FpsGame *game;
    FpsView *view;
    AssetAudioWav *wav_assets[FPS_AUDIO_EVENT_COUNT];
    AssetAudioWav *ambience_wav;
    Handle ambience_voice;
    bool is_initialized;
};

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
    }
    if (mod->view == NULL) {
        uint32_t w = (mod->window != NULL && mod->window->config.width > U32_ZERO) ? mod->window->config.width : FPS_VIEW_DEFAULT_WIDTH;
        uint32_t h = (mod->window != NULL && mod->window->config.height > U32_ZERO) ? mod->window->config.height : FPS_VIEW_DEFAULT_HEIGHT;
        EngineResult r = fps_view_create(mod->allocator, w, h, &mod->view);
        if (r != ENGINE_RESULT_OK) {
            engine_result_ignore(fps_game_destroy(mod->game));
            mod->game = NULL;
            return r;
        }
    }
    if (mod->view != NULL && mod->vfs != NULL) {
        fps_view_load_assets(mod->view, mod->vfs);
    }
    if (mod->vfs != NULL && mod->allocator != NULL) {
        for (uint32_t e = U32_ONE; e < FPS_AUDIO_EVENT_COUNT; e += U32_ONE) {
            const char *path = NULL;
            if (fps_audio_get_event_asset_path(e, &path) == ENGINE_RESULT_OK && path != NULL && mod->wav_assets[e] == NULL) {
                uint8_t *bytes = NULL;
                size_t size = SIZE_ZERO;
                if (vfs_context_read_entire_file(mod->vfs, string_view_from_cstr(path), mod->allocator, &bytes, &size) == ENGINE_RESULT_OK) {
                    engine_result_ignore(loader_audio_wav_load(mod->allocator, bytes, size, (void **)&mod->wav_assets[e]));
                    engine_result_ignore(allocator_free(mod->allocator, bytes, size));
                }
            }
        }
        if (mod->ambience_wav == NULL) {
            uint8_t *bytes = NULL;
            size_t size = SIZE_ZERO;
            if (vfs_context_read_entire_file(mod->vfs, string_view_from_cstr(FPS_WAV_AMBIENCE), mod->allocator, &bytes, &size) == ENGINE_RESULT_OK) {
                engine_result_ignore(loader_audio_wav_load(mod->allocator, bytes, size, (void **)&mod->ambience_wav));
                engine_result_ignore(allocator_free(mod->allocator, bytes, size));
            }
        }
    }
    if (mod->audio_engine != NULL && mod->ambience_wav != NULL && mod->ambience_voice.slot_index == U32_ZERO) {
        engine_result_ignore(audio_engine_play_2d(mod->audio_engine, mod->ambience_wav->samples_interleaved_f32, mod->ambience_wav->total_samples, AUDIO_BUS_SFX, FPS_VOL_QUIET, FPS_MOD_F32_ZERO, true, &mod->ambience_voice));
    }
    mod->is_initialized = true;
    return ENGINE_RESULT_OK;
}

static EngineResult fps_mod_update_cb(void *user_data, float delta_time)
{
    FpsGameModule *mod = (FpsGameModule *)user_data;
    if (mod == NULL || mod->game == NULL) {
        return ENGINE_RESULT_OK;
    }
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
        jump = inp->current_keys[PLATFORM_SCANCODE_SPACE];
        fire = (inp->current_mouse_buttons[PLATFORM_MOUSE_BUTTON_LEFT] != BYTE_ZERO);
        reload = inp->current_keys[PLATFORM_SCANCODE_R];

        if (inp->current_keys[PLATFORM_SCANCODE_LEFT]) { yaw_delta -= FPS_MODULE_KEY_TURN_SPEED * delta_time; }
        if (inp->current_keys[PLATFORM_SCANCODE_RIGHT]) { yaw_delta += FPS_MODULE_KEY_TURN_SPEED * delta_time; }
        if (inp->current_keys[PLATFORM_SCANCODE_UP]) { pitch_delta += FPS_MODULE_KEY_TURN_SPEED * delta_time; }
        if (inp->current_keys[PLATFORM_SCANCODE_DOWN]) { pitch_delta -= FPS_MODULE_KEY_TURN_SPEED * delta_time; }

        yaw_delta += inp->mouse_dx * FPS_MODULE_MOUSE_SENSITIVITY;
        pitch_delta -= inp->mouse_dy * FPS_MODULE_MOUSE_SENSITIVITY;

        for (uint32_t k = U32_ZERO; k < FPS_WEAPON_COUNT; k += U32_ONE) {
            if (inp->current_keys[PLATFORM_SCANCODE_1 + k]) {
                switch_slot = k;
            }
        }
        if (inp->current_keys[PLATFORM_SCANCODE_C]) {
            mod->game->player.stance = (mod->game->player.stance == FPS_STANCE_CROUCH) ? FPS_STANCE_STAND : FPS_STANCE_CROUCH;
        }
        if (inp->current_keys[PLATFORM_SCANCODE_Z]) {
            mod->game->player.stance = (mod->game->player.stance == FPS_STANCE_PRONE) ? FPS_STANCE_STAND : FPS_STANCE_PRONE;
        }
        if (inp->current_keys[PLATFORM_SCANCODE_V]) {
            engine_result_ignore(fps_player_toggle_camera_mode(&mod->game->player));
        }
    }

    EngineResult r = fps_game_update(mod->game, fwd, str, yaw_delta, pitch_delta, sprint, jump, fire, reload, switch_slot, delta_time);
    if (mod->audio_engine != NULL) {
        uint32_t audio_events[FPS_AUDIO_EVENT_COUNT];
        size_t audio_count = SIZE_ZERO;
        if (fps_game_poll_audio_events(mod->game, audio_events, FPS_AUDIO_EVENT_COUNT, &audio_count) == ENGINE_RESULT_OK) {
            for (size_t a = SIZE_ZERO; a < audio_count; a += SIZE_ONE) {
                uint32_t ev = audio_events[a];
                if (ev > U32_ZERO && ev < FPS_AUDIO_EVENT_COUNT && mod->wav_assets[ev] != NULL) {
                    AssetAudioWav *w = mod->wav_assets[ev];
                    float vol = FPS_VOL_NORMAL;
                    engine_result_ignore(fps_audio_get_event_volume(ev, &vol));
                    engine_result_ignore(audio_engine_play_2d(mod->audio_engine, w->samples_interleaved_f32, w->total_samples, AUDIO_BUS_SFX, vol, FPS_MOD_F32_ZERO, false, NULL));
                }
            }
        }
    }
    return r;
}

static EngineResult fps_mod_render_cb(void *user_data)
{
    FpsGameModule *mod = (FpsGameModule *)user_data;
    if (mod == NULL || mod->game == NULL || mod->view == NULL) {
        return ENGINE_RESULT_OK;
    }
    return fps_view_render(mod->view, mod->game, mod->window, FPS_MOD_FIXED_DT);
}

static void fps_mod_shutdown_cb(void *user_data)
{
    FpsGameModule *mod = (FpsGameModule *)user_data;
    if (mod == NULL) {
        return;
    }
    if (mod->audio_engine != NULL && mod->ambience_voice.slot_index != U32_ZERO) {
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
    EngineResult res = allocator_alloc_zeroed(allocator, sizeof(FpsGameModule), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&mod);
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