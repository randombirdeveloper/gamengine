#include "host/engine_host.h"
#include <stddef.h>
#include <string.h>
#include "core/core_defs.h"
#include "core/engine_app_pacer_defs.h"
#include "core/game_module.h"
#include "ecs/ecs_transform_system.h"
#include "host/host_play.h"
#include "input/input_device_state.h"
#include "math/transform3d.h"
#include "memory/frame_arena.h"
#include "memory/memory_defs.h"
#include "memory/os_memory_backend.h"
#include "physics/physics_2d/collider_2d_component.h"
#include "platform/platform_defs.h"
#include "renderer/core/camera_defs.h"
#include "renderer/passes_2d/sprite_component.h"
#include "renderer/passes_3d/mesh_3d_component.h"
#include "core/engine_bootstrap_mounts.h"
#include "host/host_internal.h"
#include "host/host_reflect.h"
#include "scene/scene_json_loader.h"

static void set_last_error(EngineHost *host, const char *err_msg)
{
    if (host != NULL && err_msg != NULL) {
        size_t len = strlen(err_msg);
        size_t max_len = HOST_MAX_ERROR_LEN - HOST_SZ_ONE;
        if (len > max_len) { len = max_len; }
        memcpy(host->last_error, err_msg, len);
        host->last_error[len] = HOST_CHAR_NULL;
    }
}

uint32_t host_abi_version(void) { return HOST_ABI_VERSION; }

EngineResult host_create(const HostConfig *config, Allocator *optional_allocator, EngineHost **out_host)
{
    if (out_host == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_host = NULL;
    Allocator *allocator = optional_allocator;
    OsMemoryBackend root_os_backend = {0};
    Allocator *root_allocator = NULL;
    bool owns_backend = false;

    if (allocator == NULL) {
        EngineResult os_res = os_memory_backend_init(&root_os_backend, &root_allocator);
        if (engine_result_is_error(os_res)) { return os_res; }
        owns_backend = true;
        allocator = root_allocator;
    }

    EngineHost *host = NULL;
    EngineResult res = allocator_alloc_zeroed(allocator, sizeof(EngineHost), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&host);
    if (engine_result_is_error(res)) { return res; }

    if (owns_backend) {
        host->root_os_backend = root_os_backend;
        host->root_os_backend.allocator_interface.allocator_state = &host->root_os_backend;
        EngineResult init_res = os_memory_backend_init(&host->os_backend, &host->allocator);
        if (engine_result_is_error(init_res)) {
            engine_result_ignore(allocator_free(&host->root_os_backend.allocator_interface, host, sizeof(EngineHost)));
            return init_res;
        }
        allocator = host->allocator;
    } else {
        host->allocator = allocator;
    }
    host->owns_os_backend = owns_backend;
    host->fixed_dt = (float)ENGINE_APP_PACER_FIXED_DT;
    set_last_error(host, HOST_ERR_MSG_NONE);
    engine_result_ignore(game_module_registry_init(&host->game_modules));

    bool is_headless = (config != NULL) ? config->is_headless : true;
    res = engine_bootstrap_init(&host->bootstrap, allocator, is_headless);
    host->has_bootstrap = engine_result_is_ok(res);
    if (host->has_bootstrap) { res = engine_subsystems_init(&host->subsystems, allocator, NULL); }
    host->has_subsystems = host->has_bootstrap && engine_result_is_ok(res);
    if (host->has_subsystems) { res = scene_manager_init(&host->scene_mgr, allocator, &host->bootstrap.vfs); }
    host->has_scene_mgr = host->has_subsystems && engine_result_is_ok(res);
    if (host->has_scene_mgr) {
        host_reflect_register_builtin(host);
        res = editor_history_init(&host->history, allocator);
    }
    if (engine_result_is_error(res)) {
        set_last_error(host, HOST_ERR_MSG_INIT_FAIL);
        engine_result_ignore(host_destroy(host));
        return res;
    }
    host->has_history = true;

    res = host_log_sink_create(allocator, NULL, NULL, &host->log_sink, &host->log_sink_state);
    if (res == ENGINE_RESULT_OK && host->bootstrap.logger != NULL) {
        engine_result_ignore(log_context_add_sink(host->bootstrap.logger, host->log_sink));
        host->has_log_sink = true;
    }

    engine_result_ignore(input_device_state_init(&host->input_state, HOST_F32_ZERO, HOST_F32_ZERO));
    if (!is_headless) {
        engine_result_ignore(scene_json_loader_load_vfs(
            &host->subsystems.ecs, host->subsystems.transform_type, host->subsystems.sprite_type,
            &host->bootstrap.vfs, string_view_from_cstr(HOST_URI_MAIN_SCENE), allocator));
    }

    host->is_initialized = true;
    *out_host = host;
    return ENGINE_RESULT_OK;
}

EngineResult host_destroy(EngineHost *host)
{
    if (host == NULL) { return ENGINE_RESULT_OK; }
    if (host->game_runtime != NULL) {
        engine_result_ignore(engine_game_runtime_destroy(host->game_runtime));
        host->game_runtime = NULL;
    }
    game_module_shutdown_active(&host->game_modules);
    if (host->has_log_sink && host->log_sink_state != NULL) {
        engine_result_ignore(host_log_sink_destroy(host->log_sink_state));
        host->log_sink_state = NULL;
        host->has_log_sink = false;
    }
    if (host->has_history) { engine_result_ignore(editor_history_cleanup(&host->history)); host->has_history = false; }
    if (host->has_scene_mgr) { engine_result_ignore(scene_manager_shutdown(&host->scene_mgr)); host->has_scene_mgr = false; }
    if (host->has_subsystems) { engine_result_ignore(engine_subsystems_cleanup(&host->subsystems)); host->has_subsystems = false; }
    if (host->has_bootstrap) { engine_result_ignore(engine_bootstrap_cleanup(&host->bootstrap)); host->has_bootstrap = false; }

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
    if (host == NULL || delta_time_seconds < HOST_F32_ZERO) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    float dt = (delta_time_seconds > HOST_MAX_DT_SEC) ? HOST_MAX_DT_SEC : delta_time_seconds;
    host->last_dt = dt;
    host->tick_count += HOST_U64_ONE;
    if (host->subsystems.has_frame_arena) { engine_result_ignore(frame_arena_begin_frame(&host->subsystems.frame_arena)); }
    if (host->play_state == HOST_PLAY_PLAYING) {
        engine_result_ignore(game_module_update_active(&host->game_modules, dt));
        host_play_tick_simulation(host, dt);
        input_device_state_new_frame(&host->input_state);
    }
    if (host->subsystems.has_ecs) {
        engine_result_ignore(ecs_transform_system_update(&host->subsystems.ecs, host->subsystems.transform_type));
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
uint64_t host_get_frame_arena_used(const EngineHost *host) { return (host != NULL && host->subsystems.has_frame_arena) ? (uint64_t)frame_arena_used_bytes(&host->subsystems.frame_arena) : HOST_U64_ZERO; }
uint64_t host_get_frame_arena_capacity(const EngineHost *host) { return (host != NULL && host->subsystems.has_frame_arena) ? (uint64_t)host->subsystems.frame_arena.arena.capacity_bytes : HOST_U64_ZERO; }
uint32_t host_get_physics_body_count(const EngineHost *host)
{
    if (host == NULL) { return HOST_U32_ZERO; }
    uint32_t count = host->subsystems.has_world2d ? host->subsystems.world2d.body_count : HOST_U32_ZERO;
    if (host->subsystems.has_world3d) { count += host->subsystems.world3d.body_count; }
    return count;
}
HostPlayState host_get_play_state(const EngineHost *host) { return (host != NULL) ? host->play_state : HOST_PLAY_STOPPED; }
void host_set_play_state(EngineHost *host, HostPlayState state) { if (host != NULL) host->play_state = state; }
void *host_get_game_instance(EngineHost *host) { return (host != NULL) ? (void *)host->game_runtime : NULL; }
bool host_is_game_mode(const EngineHost *host) { return (host != NULL) && host->is_game_mode; }
void host_set_game_mode(EngineHost *host, bool is_game) { if (host != NULL) host->is_game_mode = is_game; }

void host_input_key(EngineHost *host, uint32_t scancode, bool is_down)
{
    if (host != NULL && scancode < PLATFORM_SCANCODE_COUNT) {
        host->input_state.current_keys[scancode] = is_down ? (uint8_t)HOST_KEY_DOWN : (uint8_t)HOST_KEY_UP;
    }
}

bool host_is_key_down(const EngineHost *host, uint32_t scancode)
{
    return (host != NULL && scancode < PLATFORM_SCANCODE_COUNT) &&
           (host->input_state.current_keys[scancode] != (uint8_t)HOST_KEY_UP);
}

float host_get_fixed_dt(const EngineHost *host)
{
    return (host != NULL && host->fixed_dt > HOST_F32_ZERO) ? host->fixed_dt : (float)ENGINE_APP_PACER_FIXED_DT;
}

void host_set_fixed_dt(EngineHost *host, float fixed_dt)
{
    if (host != NULL && fixed_dt > HOST_F32_ZERO) {
        host->fixed_dt = fixed_dt;
    }
}

EngineResult host_project_open(
    EngineHost *host,
    const char *project_path,
    size_t path_len)
{
    if (host == NULL || project_path == NULL || path_len == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!host->has_bootstrap) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    StringView root_view = string_view_from_parts(project_path, path_len);
    EngineResult res = engine_bootstrap_mount_project(
        &host->bootstrap, root_view, false);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    host->changes |= HOST_CHANGE_SCENE;
    return ENGINE_RESULT_OK;
}

EngineResult host_project_close(EngineHost *host)
{
    if (host == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (host->has_scene_mgr && host->subsystems.has_ecs) {
        engine_result_ignore(scene_manager_unload_scene(&host->scene_mgr, &host->subsystems.ecs));
    }
    host->changes |= HOST_CHANGE_SCENE;
    return ENGINE_RESULT_OK;
}

EngineResult host_metrics_read(
    const EngineHost *host,
    HostMetrics *out_metrics)
{
    if (host == NULL || out_metrics == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    out_metrics->tick_count = host->tick_count;
    out_metrics->frame_arena_used_bytes = host->subsystems.has_frame_arena ?
        (uint64_t)frame_arena_used_bytes(&host->subsystems.frame_arena) : HOST_U64_ZERO;
    out_metrics->frame_arena_capacity_bytes = host->subsystems.has_frame_arena ?
        (uint64_t)host->subsystems.frame_arena.arena.capacity_bytes : HOST_U64_ZERO;
    out_metrics->active_entity_count = host->subsystems.has_ecs ?
        (uint32_t)ecs_world_entity_count(&host->subsystems.ecs) : HOST_U32_ZERO;
    out_metrics->physics_body_count = host_get_physics_body_count(host);
    out_metrics->last_delta_time = host->last_dt;
    out_metrics->fps = (host->last_dt > HOST_F32_ZERO) ? (HOST_F32_ONE / host->last_dt) : HOST_F32_ZERO;
    return ENGINE_RESULT_OK;
}

EngineResult host_change_poll(
    EngineHost *host,
    uint64_t *out_change_flags)
{
    if (host == NULL || out_change_flags == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_change_flags = host->changes;
    host->changes = HOST_CHANGE_NONE;
    return ENGINE_RESULT_OK;
}

EngineResult host_input_submit(
    EngineHost *host,
    const HostInputEvent *event)
{
    if (host == NULL || event == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (event->kind == HOST_INPUT_EVENT_KEY_DOWN || event->kind == HOST_INPUT_EVENT_KEY_UP) {
        host_input_key(host, event->scancode, event->kind == HOST_INPUT_EVENT_KEY_DOWN);
    } else if (event->kind == HOST_INPUT_EVENT_MOUSE_MOVE) {
        host->input_state.mouse_x = event->mouse_x;
        host->input_state.mouse_y = event->mouse_y;
    }
    return ENGINE_RESULT_OK;
}

EngineResult host_pick(
    EngineHost *host,
    float screen_x,
    float screen_y,
    uint32_t view_width,
    uint32_t view_height,
    HostPickResult *out_pick)
{
    return host_play_pick(host, screen_x, screen_y, view_width, view_height, out_pick);
}
