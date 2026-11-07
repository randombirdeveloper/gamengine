#include "game/dungeon_game_module_entry.h"
#include <string.h>
#include "core/core_defs.h"
#include "core/game_module_loader_defs.h"
#include "game/dungeon_game.h"
#include "game/dungeon_game_module.h"
#include "game/dungeon_game_module_defs.h"
#include "game/dungeon_game_module_entry_defs.h"
#include "game/dungeon_scene_bridge.h"
#include "memory/allocator.h"
#include "memory/memory_defs.h"
#include "platform/platform_events.h"
#include "vfs/vfs_context.h"

typedef struct DungeonEntryContext {
    Allocator *allocator;
    EngineGameHostServices services;
    DungeonGameModule *dungeon_mod;
    GameModuleDesc desc;
    bool is_initialized;
} DungeonEntryContext;

static EngineResult entry_query(EngineGameModuleDescriptor *out_desc)
{
    if (out_desc == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    memset(out_desc, (int)BYTE_ZERO, sizeof(*out_desc));
    out_desc->struct_size = sizeof(EngineGameModuleDescriptor);
    out_desc->abi_major = DUNGEON_ENTRY_ABI_MAJOR;
    out_desc->abi_minor = DUNGEON_ENTRY_ABI_MINOR;
    out_desc->module_id = DUNGEON_ENTRY_MODULE_ID;
    out_desc->game_version = DUNGEON_ENTRY_GAME_VERSION;
    out_desc->required_engine_version = DUNGEON_ENTRY_REQUIRED_ENGINE_VERSION;
    out_desc->required_capabilities = GAME_MODULE_CAPABILITY_NONE;
    return ENGINE_RESULT_OK;
}

static EngineResult entry_create(const EngineGameHostServices *services, void **out_instance)
{
    if (services == NULL || services->allocator == NULL || out_instance == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_instance = NULL;
    DungeonEntryContext *ctx = NULL;
    EngineResult res = allocator_alloc_zeroed(services->allocator, sizeof(DungeonEntryContext),
        MEMORY_PTR_ALIGNMENT_BYTES, (void **)&ctx);
    if (res != ENGINE_RESULT_OK) { return res; }
    ctx->allocator = services->allocator;
    ctx->services = *services;
    uint64_t seed = (services->seed != U64_ZERO) ? services->seed : DUNGEON_ENTRY_DEFAULT_SEED;
    res = dungeon_game_module_create(services->allocator, services->window, services->input_mgr, seed, &ctx->dungeon_mod);
    if (res != ENGINE_RESULT_OK) {
        engine_result_ignore(allocator_free(services->allocator, ctx, sizeof(DungeonEntryContext)));
        return res;
    }
    if (ctx->dungeon_mod != NULL) {
        engine_result_ignore(dungeon_game_module_get_desc(ctx->dungeon_mod, &ctx->desc));
    }
    *out_instance = ctx;
    return ENGINE_RESULT_OK;
}

static EngineResult entry_initialize(void *instance)
{
    DungeonEntryContext *ctx = (DungeonEntryContext *)instance;
    if (ctx == NULL || ctx->dungeon_mod == NULL || ctx->desc.vtable.init == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult res = ctx->desc.vtable.init(ctx->desc.user_data);
    if (res == ENGINE_RESULT_OK) { ctx->is_initialized = true; }
    return res;
}

static EngineResult entry_load_scene(void *instance, const char *scene_uri)
{
    DungeonEntryContext *ctx = (DungeonEntryContext *)instance;
    if (ctx == NULL || ctx->dungeon_mod == NULL || scene_uri == NULL || ctx->services.vfs == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    DungeonGame *game = dungeon_game_module_get_game(ctx->dungeon_mod);
    bool is_dungeon = false;
    return dungeon_scene_bridge_load_ecs_vfs(
        ctx->services.ecs,
        (ComponentTypeId)U32_ZERO,
        (ComponentTypeId)U32_ZERO,
        game,
        ctx->services.vfs,
        string_view_from_cstr(scene_uri),
        ctx->allocator,
        &is_dungeon);
}

static EngineResult entry_handle_event(void *instance, const EngineGameEvent *event)
{
    DungeonEntryContext *ctx = (DungeonEntryContext *)instance;
    if (ctx == NULL || ctx->dungeon_mod == NULL || event == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (event->type == (uint32_t)PLATFORM_EVENT_KEY_DOWN) {
        dungeon_game_module_handle_key_down(ctx->dungeon_mod, event->code);
    }
    return ENGINE_RESULT_OK;
}

static EngineResult entry_fixed_update(void *instance, const EngineGameFrameContext *frame)
{
    DungeonEntryContext *ctx = (DungeonEntryContext *)instance;
    if (ctx == NULL || ctx->dungeon_mod == NULL || frame == NULL || ctx->desc.vtable.update == NULL) {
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
    (void)frame;
    DungeonEntryContext *ctx = (DungeonEntryContext *)instance;
    if (ctx == NULL || ctx->dungeon_mod == NULL || ctx->desc.vtable.render == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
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
    (void)has_focus;
    return (instance != NULL) ? ENGINE_RESULT_OK : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult entry_save_state(void *instance, const char *save_uri)
{
    DungeonEntryContext *ctx = (DungeonEntryContext *)instance;
    if (ctx == NULL || save_uri == NULL || ctx->dungeon_mod == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    DungeonGame *game = dungeon_game_module_get_game(ctx->dungeon_mod);
    if (game == NULL) { return ENGINE_RESULT_OK; }
    game->last_save = (DungeonSaveData){
        DUNGEON_SAVE_MAGIC, DUNGEON_SAVE_VERSION, game->floor.current_floor,
        game->inventory.gold, game->inventory.weapon.tier, game->inventory.weapon.enchantment,
        game->player.health, game->player.max_health};
    size_t written = SIZE_ZERO;
    return dungeon_save_serialize(&game->last_save, game->save_buffer, sizeof(game->save_buffer), &written);
}

static EngineResult entry_load_state(void *instance, const char *save_uri)
{
    DungeonEntryContext *ctx = (DungeonEntryContext *)instance;
    if (ctx == NULL || save_uri == NULL || ctx->dungeon_mod == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    DungeonGame *game = dungeon_game_module_get_game(ctx->dungeon_mod);
    if (game == NULL) { return ENGINE_RESULT_OK; }
    DungeonSaveData loaded = {0};
    if (dungeon_save_deserialize(game->save_buffer, sizeof(game->save_buffer), &loaded) == ENGINE_RESULT_OK) {
        game->last_save = loaded;
        game->floor.current_floor = loaded.floor;
        game->inventory.gold = loaded.gold;
        game->inventory.weapon.tier = loaded.weapon_tier;
        game->inventory.weapon.enchantment = loaded.enchantment;
        game->player.health = loaded.player_health;
        game->player.max_health = loaded.player_max_health;
    }
    return ENGINE_RESULT_OK;
}

static EngineResult entry_query_capability(
    void *instance, EngineGameCapability capability, void *out_data, size_t out_size)
{
    (void)capability;
    (void)out_data;
    (void)out_size;
    return (instance != NULL) ? ENGINE_RESULT_ERR_NOT_FOUND : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult entry_shutdown(void *instance)
{
    DungeonEntryContext *ctx = (DungeonEntryContext *)instance;
    if (ctx == NULL || ctx->dungeon_mod == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (ctx->is_initialized && ctx->desc.vtable.shutdown != NULL) {
        ctx->desc.vtable.shutdown(ctx->desc.user_data);
        ctx->is_initialized = false;
    }
    return ENGINE_RESULT_OK;
}

static EngineResult entry_destroy(void *instance)
{
    DungeonEntryContext *ctx = (DungeonEntryContext *)instance;
    if (ctx == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    Allocator *allocator = ctx->allocator;
    if (ctx->dungeon_mod != NULL) {
        engine_result_ignore(dungeon_game_module_destroy(ctx->dungeon_mod));
        ctx->dungeon_mod = NULL;
    }
    return allocator_free(allocator, ctx, sizeof(DungeonEntryContext));
}

EngineResult dungeon_game_module_query(const EngineGameModuleQuery *query, EngineGameModuleApi *out_api)
{
    if (query == NULL || out_api == NULL || query->host_abi_major != DUNGEON_ENTRY_ABI_MAJOR) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(out_api, (int)BYTE_ZERO, sizeof(*out_api));
    out_api->struct_size = sizeof(EngineGameModuleApi);
    out_api->abi_major = DUNGEON_ENTRY_ABI_MAJOR;
    out_api->abi_minor = DUNGEON_ENTRY_ABI_MINOR;
    out_api->module_id = DUNGEON_ENTRY_MODULE_ID;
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
    return dungeon_game_module_query(query, out_api);
}
#endif
