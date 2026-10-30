#include "host/engine_host.h"
#include <string.h>
#include "core/core_defs.h"
#include "ecs/ecs_transform_system.h"
#include "game/dungeon_game.h"
#include "game/dungeon_view.h"
#include "game/dungeon_view_defs.h"
#include "input/input_device_state.h"
#include "memory/frame_arena.h"
#include "memory/memory_defs.h"
#include "memory/os_memory_backend.h"
#include "platform/platform_defs.h"

struct EngineHost {
    Allocator *allocator;
    OsMemoryBackend os_backend;
    OsMemoryBackend root_os_backend;
    bool owns_os_backend;
    EngineBootstrap bootstrap;
    EngineSubsystems subsystems;
    SceneManager scene_mgr;
    EditorHistory history;
    DungeonGame *dungeon_game;
    DungeonView *dungeon_view;
    InputDeviceState input_state;
    HostLogSinkState *log_sink_state;
    LogSink log_sink;
    char last_error[HOST_MAX_ERROR_LEN];
    uint64_t tick_count;
    HostPlayState play_state;
    bool is_initialized;
    bool has_bootstrap;
    bool has_subsystems;
    bool has_scene_mgr;
    bool has_history;
    bool has_dungeon;
    bool has_log_sink;
    bool is_dungeon_mode;
};

static void set_last_error(EngineHost *host, const char *err_msg)
{
    if (host != NULL && err_msg != NULL) {
        size_t len = strlen(err_msg);
        size_t max_len = HOST_MAX_ERROR_LEN - HOST_SZ_ONE;
        if (len > max_len) {
            len = max_len;
        }
        memcpy(host->last_error, err_msg, len);
        host->last_error[len] = HOST_CHAR_NULL;
    }
}

uint32_t host_abi_version(void)
{
    return HOST_ABI_VERSION;
}

EngineResult host_create(
    const HostConfig *config,
    Allocator *optional_allocator,
    EngineHost **out_host)
{
    if (out_host == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_host = NULL;

    Allocator *allocator = optional_allocator;
    OsMemoryBackend root_os_backend = {0};
    Allocator *root_allocator = NULL;
    bool owns_backend = false;

    if (allocator == NULL) {
        EngineResult os_res = os_memory_backend_init(&root_os_backend, &root_allocator);
        if (engine_result_is_error(os_res)) {
            return os_res;
        }
        owns_backend = true;
        allocator = root_allocator;
    }

    EngineHost *host = NULL;
    EngineResult res = allocator_alloc_zeroed(
        allocator,
        sizeof(EngineHost),
        MEMORY_PTR_ALIGNMENT_BYTES,
        (void **)&host);
    if (engine_result_is_error(res)) {
        return res;
    }

    if (owns_backend) {
        host->root_os_backend = root_os_backend;
        EngineResult init_res = os_memory_backend_init(&host->os_backend, &host->allocator);
        if (engine_result_is_error(init_res)) {
            return init_res;
        }
        allocator = host->allocator;
    } else {
        host->allocator = allocator;
    }
    host->owns_os_backend = owns_backend;
    set_last_error(host, HOST_ERR_MSG_NONE);

    bool is_headless = (config != NULL) ? config->is_headless : true;
    res = engine_bootstrap_init(&host->bootstrap, allocator, is_headless);
    if (engine_result_is_error(res)) {
        set_last_error(host, HOST_ERR_MSG_INIT_FAIL);
        engine_result_ignore(host_destroy(host));
        return res;
    }
    host->has_bootstrap = true;

    res = engine_subsystems_init(&host->subsystems, allocator, NULL);
    if (engine_result_is_error(res)) {
        set_last_error(host, HOST_ERR_MSG_INIT_FAIL);
        engine_result_ignore(host_destroy(host));
        return res;
    }
    host->has_subsystems = true;

    res = scene_manager_init(&host->scene_mgr, allocator, &host->bootstrap.vfs);
    if (engine_result_is_error(res)) {
        set_last_error(host, HOST_ERR_MSG_INIT_FAIL);
        engine_result_ignore(host_destroy(host));
        return res;
    }
    host->has_scene_mgr = true;

    res = editor_history_init(&host->history, allocator);
    if (engine_result_is_error(res)) {
        set_last_error(host, HOST_ERR_MSG_INIT_FAIL);
        engine_result_ignore(host_destroy(host));
        return res;
    }
    host->has_history = true;

    res = host_log_sink_create(
        allocator,
        NULL,
        NULL,
        &host->log_sink,
        &host->log_sink_state);
    if (res == ENGINE_RESULT_OK && host->bootstrap.logger != NULL) {
        engine_result_ignore(log_context_add_sink(host->bootstrap.logger, host->log_sink));
        host->has_log_sink = true;
    }

    res = dungeon_game_create(allocator, DUNGEON_GEN_DEFAULT_SEED, &host->dungeon_game);
    if (res == ENGINE_RESULT_OK) {
        res = dungeon_view_create(allocator, DUNGEON_VIEW_WIDTH, DUNGEON_VIEW_HEIGHT, &host->dungeon_view);
        if (res == ENGINE_RESULT_OK) {
            engine_result_ignore(input_device_state_init(&host->input_state, HOST_F32_ZERO, HOST_F32_ZERO));
            host->has_dungeon = true;
        }
    }

    host->is_initialized = true;
    host->is_dungeon_mode = true;
    *out_host = host;
    return ENGINE_RESULT_OK;
}

EngineResult host_destroy(EngineHost *host)
{
    if (host == NULL) {
        return ENGINE_RESULT_OK;
    }

    if (host->has_dungeon) {
        if (host->dungeon_view != NULL) {
            engine_result_ignore(dungeon_view_destroy(host->dungeon_view));
            host->dungeon_view = NULL;
        }
        if (host->dungeon_game != NULL) {
            engine_result_ignore(dungeon_game_destroy(host->dungeon_game));
            host->dungeon_game = NULL;
        }
        host->has_dungeon = false;
    }

    if (host->has_log_sink && host->log_sink_state != NULL) {
        engine_result_ignore(host_log_sink_destroy(host->log_sink_state));
        host->log_sink_state = NULL;
        host->has_log_sink = false;
    }

    if (host->has_history) {
        engine_result_ignore(editor_history_cleanup(&host->history));
        host->has_history = false;
    }

    if (host->has_scene_mgr) {
        engine_result_ignore(scene_manager_shutdown(&host->scene_mgr));
        host->has_scene_mgr = false;
    }

    if (host->has_subsystems) {
        engine_result_ignore(engine_subsystems_cleanup(&host->subsystems));
        host->has_subsystems = false;
    }

    if (host->has_bootstrap) {
        engine_result_ignore(engine_bootstrap_cleanup(&host->bootstrap));
        host->has_bootstrap = false;
    }

    Allocator *allocator = host->allocator;
    bool owns_os = host->owns_os_backend;
    OsMemoryBackend root_os = host->root_os_backend;

    if (owns_os) {
        root_os.allocator_interface.allocator_state = &root_os;
        return allocator_free(&root_os.allocator_interface, host, sizeof(EngineHost));
    }

    return allocator_free(allocator, host, sizeof(EngineHost));
}

EngineResult host_tick(EngineHost *host, float delta_time_seconds)
{
    if (host == NULL || delta_time_seconds < HOST_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    host->tick_count += HOST_U64_ONE;

    if (host->subsystems.has_frame_arena) {
        engine_result_ignore(frame_arena_begin_frame(&host->subsystems.frame_arena));
    }

    if (host->subsystems.has_ecs) {
        engine_result_ignore(ecs_transform_system_update(&host->subsystems.ecs, host->subsystems.transform_type));
    }

    if (host->has_dungeon && host->play_state == HOST_PLAY_PLAYING && host->is_dungeon_mode) {
        engine_result_ignore(dungeon_game_handle_input(host->dungeon_game, &host->input_state));
        engine_result_ignore(dungeon_game_update(host->dungeon_game, delta_time_seconds));
        input_device_state_new_frame(&host->input_state);
    }

    return ENGINE_RESULT_OK;
}

void host_set_log_callback(EngineHost *host, HostLogCallback callback, void *user_data)
{
    if (host != NULL && host->log_sink_state != NULL) host_log_sink_set_callback(host->log_sink_state, callback, user_data);
}

const char *host_last_error(const EngineHost *host) { return (host != NULL) ? host->last_error : HOST_ERR_MSG_INVALID_ARG; }
bool host_is_initialized(const EngineHost *host) { return (host != NULL) && host->is_initialized; }
uint64_t host_get_tick_count(const EngineHost *host) { return (host != NULL) ? host->tick_count : HOST_U64_ZERO; }
EcsWorld *host_get_ecs_world(EngineHost *host) { return (host != NULL && host->subsystems.has_ecs) ? &host->subsystems.ecs : NULL; }
SceneManager *host_get_scene_manager(EngineHost *host) { return (host != NULL && host->has_scene_mgr) ? &host->scene_mgr : NULL; }
EditorHistory *host_get_history(EngineHost *host) { return (host != NULL && host->has_history) ? &host->history : NULL; }
EngineBootstrap *host_get_bootstrap(EngineHost *host) { return (host != NULL && host->has_bootstrap) ? &host->bootstrap : NULL; }
EngineSubsystems *host_get_subsystems(EngineHost *host) { return (host != NULL && host->has_subsystems) ? &host->subsystems : NULL; }
HostPlayState host_get_play_state(const EngineHost *host) { return (host != NULL) ? host->play_state : HOST_PLAY_STOPPED; }
void host_set_play_state(EngineHost *host, HostPlayState state) { if (host != NULL) host->play_state = state; }
void *host_get_dungeon_game(EngineHost *host) { return (host != NULL) ? (void *)host->dungeon_game : NULL; }
void *host_get_dungeon_view(EngineHost *host) { return (host != NULL) ? (void *)host->dungeon_view : NULL; }
bool host_is_dungeon_mode(const EngineHost *host) { return (host != NULL) && host->is_dungeon_mode; }
void host_set_dungeon_mode(EngineHost *host, bool is_dungeon) { if (host != NULL) host->is_dungeon_mode = is_dungeon; }

void host_input_key(EngineHost *host, uint32_t scancode, bool is_down)
{
    if (host != NULL && scancode < PLATFORM_SCANCODE_COUNT) {
        host->input_state.current_keys[scancode] = is_down ? (uint8_t)HOST_KEY_DOWN : (uint8_t)HOST_KEY_UP;
    }
}
