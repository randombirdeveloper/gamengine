#include "game/fps_game_module_entry.h"
#include "game/fps_ceiling_light.h"
#include <string.h>
#include "core/core_defs.h"
#include "core/game_module_loader_defs.h"
#include "game/fps_game.h"
#include "game/fps_game_interpolation.h"
#include "game/fps_game_module.h"
#include "game/fps_game_module_defs.h"
#include "game/fps_game_module_entry_defs.h"
#include "game/fps_gpu_snapshot.h"
#include "gameplay/game_save_manager.h"
#include "memory/allocator.h"
#include "memory/memory_defs.h"
#include "platform/platform_events.h"
#include "vfs/vfs_context.h"

typedef struct FpsEntryContext {
    Allocator *allocator;
    EngineGameHostServices services;
    FpsGameModule *fps_mod;
    GameModuleDesc desc;
    bool is_initialized;
} FpsEntryContext;

static EngineResult entry_query(EngineGameModuleDescriptor *out_desc)
{
    if (out_desc == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    memset(out_desc, (int)BYTE_ZERO, sizeof(*out_desc));
    out_desc->struct_size = sizeof(EngineGameModuleDescriptor);
    out_desc->abi_major = FPS_ENTRY_ABI_MAJOR;
    out_desc->abi_minor = FPS_ENTRY_ABI_MINOR;
    out_desc->module_id = FPS_ENTRY_MODULE_ID;
    out_desc->game_version = FPS_ENTRY_GAME_VERSION;
    out_desc->required_engine_version = FPS_ENTRY_REQUIRED_ENGINE_VERSION;
    out_desc->required_capabilities = GAME_MODULE_CAPABILITY_NONE;
    return ENGINE_RESULT_OK;
}

static EngineResult entry_create(const EngineGameHostServices *services, void **out_instance)
{
    if (services == NULL || services->allocator == NULL || out_instance == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_instance = NULL;
    FpsEntryContext *ctx = NULL;
    EngineResult res = allocator_alloc_zeroed(services->allocator, sizeof(FpsEntryContext),
        MEMORY_PTR_ALIGNMENT_BYTES, (void **)&ctx);
    if (res != ENGINE_RESULT_OK) { return res; }
    ctx->allocator = services->allocator;
    ctx->services = *services;
    res = fps_game_module_create(services->allocator, services->window, services->input_mgr, &ctx->fps_mod);
    if (res != ENGINE_RESULT_OK) {
        engine_result_ignore(allocator_free(services->allocator, ctx, sizeof(FpsEntryContext)));
        return res;
    }
    if (ctx->fps_mod != NULL) {
        fps_game_module_set_i18n(ctx->fps_mod, services->i18n);
        fps_game_module_set_ecs(ctx->fps_mod, services->ecs);
        if (services->vfs != NULL) {
            engine_result_ignore(fps_game_module_set_audio(ctx->fps_mod, services->audio_engine, services->vfs));
        }
        engine_result_ignore(fps_game_module_get_desc(ctx->fps_mod, &ctx->desc));
    }
    *out_instance = ctx;
    return ENGINE_RESULT_OK;
}

static EngineResult entry_initialize(void *instance)
{
    FpsEntryContext *ctx = (FpsEntryContext *)instance;
    if (ctx == NULL || ctx->fps_mod == NULL || ctx->desc.vtable.init == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult res = ctx->desc.vtable.init(ctx->desc.user_data);
    if (res == ENGINE_RESULT_OK) { ctx->is_initialized = true; }
    return res;
}

static EngineResult entry_load_scene(void *instance, const char *scene_uri)
{
    FpsEntryContext *ctx = (FpsEntryContext *)instance;
    if (ctx == NULL || ctx->fps_mod == NULL || scene_uri == NULL || ctx->services.vfs == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint8_t *buf = NULL;
    size_t sz = SIZE_ZERO;
    EngineResult res = vfs_context_read_entire_file(ctx->services.vfs,
        string_view_from_cstr(scene_uri), ctx->allocator, &buf, &sz);
    if (res == ENGINE_RESULT_OK && buf != NULL) {
        res = fps_game_module_bind_scene_json(ctx->fps_mod, (const char *)buf, sz);
        engine_result_ignore(allocator_free(ctx->allocator, buf, sz));
    }
    return res;
}

static EngineResult entry_handle_event(void *instance, const EngineGameEvent *event)
{
    FpsEntryContext *ctx = (FpsEntryContext *)instance;
    if (ctx == NULL || ctx->fps_mod == NULL || event == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (event->type == (uint32_t)PLATFORM_EVENT_KEY_DOWN) {
        fps_game_module_handle_key_down(ctx->fps_mod, event->code);
    }
    return ENGINE_RESULT_OK;
}

static EngineResult entry_fixed_update(void *instance, const EngineGameFrameContext *frame)
{
    FpsEntryContext *ctx = (FpsEntryContext *)instance;
    if (ctx == NULL || ctx->fps_mod == NULL || frame == NULL || ctx->desc.vtable.update == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return ctx->desc.vtable.update(ctx->desc.user_data, frame->fixed_delta_seconds);
}

static EngineResult entry_render_extract(void *instance, const EngineGameFrameContext *frame)
{
    (void)frame;
    return (instance != NULL) ? ENGINE_RESULT_OK : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult entry_render(void *instance, const EngineGameFrameContext *frame)
{
    FpsEntryContext *ctx = (FpsEntryContext *)instance;
    if (ctx == NULL || ctx->fps_mod == NULL || frame == NULL || ctx->desc.vtable.render == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    fps_game_module_set_render_alpha(ctx->fps_mod, frame->render_alpha);
    fps_game_module_set_frame_clock(ctx->fps_mod, frame->frame_id, frame->frame_delta_seconds);
    return ctx->desc.vtable.render(ctx->desc.user_data);
}

static EngineResult entry_resize(void *instance, uint32_t width, uint32_t height)
{
    (void)width;
    (void)height;
    return (instance != NULL) ? ENGINE_RESULT_OK : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult entry_focus_changed(void *instance, bool has_focus)
{
    FpsEntryContext *ctx = (FpsEntryContext *)instance;
    if (ctx == NULL || ctx->fps_mod == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (!has_focus) {
        FpsGame *game = fps_game_module_get_game(ctx->fps_mod);
        if (game != NULL) { game->is_paused = true; }
    }
    return ENGINE_RESULT_OK;
}

static EngineResult entry_save_state(void *instance, const char *save_uri)
{
    FpsEntryContext *ctx = (FpsEntryContext *)instance;
    if (ctx == NULL || ctx->fps_mod == NULL || save_uri == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (ctx->services.vfs == NULL) {
        return ENGINE_RESULT_OK;
    }
    FpsGame *game = fps_game_module_get_game(ctx->fps_mod);
    if (game == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    GameSaveData save = {0};
    save.magic = GAME_SAVE_MAGIC;
    save.schema_version = GAME_SAVE_SCHEMA_VERSION;
    save.player_health = (float)game->player.health;
    save.player_max_health = (float)game->player.max_health;
    save.playtime_seconds = game->elapsed_seconds;
    save.player_position = game->player.position;
    EngineResult status = fps_ceiling_light_save(&game->room_lights, &save);
    if (status != ENGINE_RESULT_OK) { return status; }
    return game_save_manager_save_checkpoint(ctx->services.vfs, ctx->allocator, &save);
}

static EngineResult entry_load_state(void *instance, const char *save_uri)
{
    FpsEntryContext *ctx = (FpsEntryContext *)instance;
    if (ctx == NULL || ctx->fps_mod == NULL || save_uri == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (ctx->services.vfs == NULL) {
        return ENGINE_RESULT_OK;
    }
    FpsGame *game = fps_game_module_get_game(ctx->fps_mod);
    if (game == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    GameSaveData loaded = {0};
    GameSaveLoadStatus status = GAME_SAVE_LOAD_NOT_FOUND;
    EngineResult res = game_save_manager_load(ctx->services.vfs, ctx->allocator, &loaded, &status);
    if (res == ENGINE_RESULT_OK) {
        game->player.health = (uint32_t)loaded.player_health;
        game->player.max_health = (uint32_t)loaded.player_max_health;
        game->elapsed_seconds = loaded.playtime_seconds;
        game->player.position = loaded.player_position;
        res = fps_ceiling_light_load(&game->room_lights, &loaded);
    }
    return res;
}

static EngineResult entry_query_capability(
    void *instance, EngineGameCapability capability, void *out_data, size_t out_size)
{
    FpsEntryContext *ctx = (FpsEntryContext *)instance;
    if (ctx == NULL || ctx->fps_mod == NULL || out_data == NULL || out_size == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (capability == ENGINE_GAME_CAPABILITY_MOUSE_CAPTURE) {
        if (out_size < sizeof(bool)) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
        const FpsGame *game = fps_game_module_get_game(ctx->fps_mod);
        bool capture = (game != NULL && !game->is_paused && !game->is_game_over && !game->is_victory);
        memcpy(out_data, &capture, sizeof(bool));
        return ENGINE_RESULT_OK;
    }
    if (capability == ENGINE_GAME_CAPABILITY_SNAPSHOT) {
        if (out_size < sizeof(EngineGameSnapshotQuery)) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
        const EngineGameSnapshotQuery *snap = (const EngineGameSnapshotQuery *)out_data;
        if (snap->uri == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
        return fps_game_module_save_snapshot(ctx->fps_mod, string_view_from_cstr(snap->uri), snap->variant);
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

static EngineResult entry_shutdown(void *instance)
{
    FpsEntryContext *ctx = (FpsEntryContext *)instance;
    if (ctx == NULL || ctx->fps_mod == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (ctx->is_initialized && ctx->desc.vtable.shutdown != NULL) {
        ctx->desc.vtable.shutdown(ctx->desc.user_data);
        ctx->is_initialized = false;
    }
    return ENGINE_RESULT_OK;
}

static EngineResult entry_destroy(void *instance)
{
    FpsEntryContext *ctx = (FpsEntryContext *)instance;
    if (ctx == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    Allocator *allocator = ctx->allocator;
    if (ctx->fps_mod != NULL) {
        engine_result_ignore(fps_game_module_destroy(ctx->fps_mod));
        ctx->fps_mod = NULL;
    }
    return allocator_free(allocator, ctx, sizeof(FpsEntryContext));
}

EngineResult fps_game_module_query(const EngineGameModuleQuery *query, EngineGameModuleApi *out_api)
{
    if (query == NULL || out_api == NULL || query->host_abi_major != FPS_ENTRY_ABI_MAJOR) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(out_api, (int)BYTE_ZERO, sizeof(*out_api));
    out_api->struct_size = sizeof(EngineGameModuleApi);
    out_api->abi_major = FPS_ENTRY_ABI_MAJOR;
    out_api->abi_minor = FPS_ENTRY_ABI_MINOR;
    out_api->module_id = FPS_ENTRY_MODULE_ID;
    out_api->query = entry_query;
    out_api->create = entry_create;
    out_api->initialize = entry_initialize;
    out_api->load_scene = entry_load_scene;
    out_api->handle_event = entry_handle_event;
    out_api->fixed_update = entry_fixed_update;
    out_api->render_extract = entry_render_extract;
    out_api->render = entry_render;
    out_api->resize = entry_resize;
    out_api->focus_changed = entry_focus_changed;
    out_api->save_state = entry_save_state;
    out_api->load_state = entry_load_state;
    out_api->query_capability = entry_query_capability;
    out_api->shutdown = entry_shutdown;
    out_api->destroy = entry_destroy;
    return ENGINE_RESULT_OK;
}

#if defined(ENGINE_BUILD_DYNAMIC_GAME_MODULE)
EngineResult engine_game_module_query(const EngineGameModuleQuery *query, EngineGameModuleApi *out_api)
{
    return fps_game_module_query(query, out_api);
}
#endif
