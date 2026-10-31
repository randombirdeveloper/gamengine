#include "host/engine_host.h"
#include <stddef.h>
#include <string.h>
#include <time.h>
#include "core/core_defs.h"
#include "core/game_module.h"
#include "ecs/ecs_transform_system.h"
#include "game/dungeon_game.h"
#include "game/dungeon_scene_bridge.h"
#include "game/dungeon_view.h"
#include "game/dungeon_view_defs.h"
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

struct EngineHost {
    Allocator *allocator;
    OsMemoryBackend os_backend;
    OsMemoryBackend root_os_backend;
    bool owns_os_backend;
    EngineBootstrap bootstrap;
    EngineSubsystems subsystems;
    SceneManager scene_mgr;
    EditorHistory history;
    GameModuleRegistry game_modules;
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
        if (len > max_len) { len = max_len; }
        memcpy(host->last_error, err_msg, len);
        host->last_error[len] = HOST_CHAR_NULL;
    }
}

static void register_builtin_reflection(EngineHost *host)
{
    static const PropertyFieldDesc tf_fields[] = {
        { HOST_REFL_FIELD_POSITION, PROPERTY_FIELD_VEC3, offsetof(Transform3D, position), sizeof(Vec3) },
        { HOST_REFL_FIELD_ROTATION, PROPERTY_FIELD_QUAT, offsetof(Transform3D, rotation), sizeof(Quat) },
        { HOST_REFL_FIELD_SCALE, PROPERTY_FIELD_VEC3, offsetof(Transform3D, scale), sizeof(Vec3) }
    };
    const ComponentReflectionDesc tf_desc = { HOST_REFL_NAME_TRANSFORM, HOST_REFL_SCHEMA_VER, sizeof(Transform3D), _Alignof(Transform3D), tf_fields, sizeof(tf_fields) / sizeof(tf_fields[HOST_SZ_ZERO]) };
    static const PropertyFieldDesc sp_fields[] = {
        { HOST_REFL_FIELD_SIZE, PROPERTY_FIELD_VEC2, offsetof(Sprite2DComponent, size), sizeof(Vec2) },
        { HOST_REFL_FIELD_COLOR_TINT, PROPERTY_FIELD_VEC4, offsetof(Sprite2DComponent, color_tint), sizeof(Vec4) },
        { HOST_REFL_FIELD_VISIBLE, PROPERTY_FIELD_BOOL, offsetof(Sprite2DComponent, visible), sizeof(bool) }
    };
    const ComponentReflectionDesc sp_desc = { HOST_REFL_NAME_SPRITE, HOST_REFL_SCHEMA_VER, sizeof(Sprite2DComponent), _Alignof(Sprite2DComponent), sp_fields, sizeof(sp_fields) / sizeof(sp_fields[HOST_SZ_ZERO]) };
    static const PropertyFieldDesc cam_fields[] = {
        { HOST_REFL_FIELD_FOV, PROPERTY_FIELD_FLOAT32, offsetof(CameraComponent, fov_y_degrees), sizeof(float) },
        { HOST_REFL_FIELD_ORTHO, PROPERTY_FIELD_FLOAT32, offsetof(CameraComponent, ortho_size), sizeof(float) }
    };
    const ComponentReflectionDesc cam_desc = { HOST_REFL_NAME_CAMERA, HOST_REFL_SCHEMA_VER, sizeof(CameraComponent), _Alignof(CameraComponent), cam_fields, sizeof(cam_fields) / sizeof(cam_fields[HOST_SZ_ZERO]) };
    static const PropertyFieldDesc rb2d_fields[] = {
        { HOST_REFL_FIELD_BODY_TYPE, PROPERTY_FIELD_INT32, offsetof(RigidBody2DComponent, type), sizeof(int32_t) },
        { HOST_REFL_FIELD_MASS, PROPERTY_FIELD_FLOAT32, offsetof(RigidBody2DComponent, mass), sizeof(float) },
        { HOST_REFL_FIELD_GRAVITY_SCALE, PROPERTY_FIELD_FLOAT32, offsetof(RigidBody2DComponent, gravity_scale), sizeof(float) },
        { HOST_REFL_FIELD_LINEAR_VEL, PROPERTY_FIELD_VEC2, offsetof(RigidBody2DComponent, linear_velocity), sizeof(Vec2) },
        { HOST_REFL_FIELD_IS_PLAYER, PROPERTY_FIELD_BOOL, offsetof(RigidBody2DComponent, is_player), sizeof(bool) },
        { HOST_REFL_FIELD_IS_ENEMY, PROPERTY_FIELD_BOOL, offsetof(RigidBody2DComponent, is_enemy), sizeof(bool) }
    };
    const ComponentReflectionDesc rb2d_desc = { HOST_REFL_NAME_RB2D, HOST_REFL_SCHEMA_VER, sizeof(RigidBody2DComponent), _Alignof(RigidBody2DComponent), rb2d_fields, sizeof(rb2d_fields) / sizeof(rb2d_fields[HOST_SZ_ZERO]) };
    static const PropertyFieldDesc col2d_fields[] = {
        { HOST_REFL_FIELD_HALF_EXTENTS, PROPERTY_FIELD_VEC2, offsetof(Collider2DComponent, half_extents), sizeof(Vec2) },
        { HOST_REFL_FIELD_RADIUS, PROPERTY_FIELD_FLOAT32, offsetof(Collider2DComponent, radius), sizeof(float) },
        { HOST_REFL_FIELD_IS_TRIGGER, PROPERTY_FIELD_BOOL, offsetof(Collider2DComponent, is_trigger), sizeof(bool) }
    };
    const ComponentReflectionDesc col2d_desc = { HOST_REFL_NAME_COL2D, HOST_REFL_SCHEMA_VER, sizeof(Collider2DComponent), _Alignof(Collider2DComponent), col2d_fields, sizeof(col2d_fields) / sizeof(col2d_fields[HOST_SZ_ZERO]) };
    engine_result_ignore(scene_manager_register_component(&host->scene_mgr, host->subsystems.transform_type, &tf_desc));
    engine_result_ignore(scene_manager_register_component(&host->scene_mgr, host->subsystems.sprite_type, &sp_desc));
    engine_result_ignore(scene_manager_register_component(&host->scene_mgr, host->subsystems.camera_type, &cam_desc));
    engine_result_ignore(scene_manager_register_component(&host->scene_mgr, host->subsystems.rb2d_type, &rb2d_desc));
    engine_result_ignore(scene_manager_register_component(&host->scene_mgr, host->subsystems.col2d_type, &col2d_desc));
    const ComponentReflectionDesc *mesh_desc = mesh_3d_component_get_reflection_desc();
    if (mesh_desc != NULL) {
        engine_result_ignore(scene_manager_register_component(&host->scene_mgr, host->subsystems.mesh_type, mesh_desc));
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
        register_builtin_reflection(host);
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

    struct timespec ts = {0};
    uint64_t seed = (!is_headless && timespec_get(&ts, TIME_UTC) != HOST_TIME_FAILURE && ts.tv_nsec > HOST_TIME_FAILURE) ? (uint64_t)ts.tv_nsec : DUNGEON_GEN_DEFAULT_SEED;
    res = dungeon_game_create(allocator, seed, &host->dungeon_game);
    if (res == ENGINE_RESULT_OK) {
        res = dungeon_view_create(allocator, DUNGEON_VIEW_WIDTH, DUNGEON_VIEW_HEIGHT, &host->dungeon_view);
        if (res == ENGINE_RESULT_OK) {
            engine_result_ignore(input_device_state_init(&host->input_state, HOST_F32_ZERO, HOST_F32_ZERO));
            host->has_dungeon = true;
            host->is_dungeon_mode = true;
            if (!is_headless) {
                engine_result_ignore(dungeon_scene_bridge_load_ecs_vfs(
                    &host->subsystems.ecs, host->subsystems.transform_type, host->subsystems.sprite_type,
                    host->dungeon_game, &host->bootstrap.vfs, string_view_from_cstr(HOST_URI_MAIN_SCENE),
                    allocator, &host->is_dungeon_mode));
            }
        }
    }

    host->is_initialized = true;
    *out_host = host;
    return ENGINE_RESULT_OK;
}

EngineResult host_destroy(EngineHost *host)
{
    if (host == NULL) { return ENGINE_RESULT_OK; }
    game_module_shutdown_active(&host->game_modules);
    if (host->has_dungeon) {
        if (host->dungeon_view != NULL) { engine_result_ignore(dungeon_view_destroy(host->dungeon_view)); }
        if (host->dungeon_game != NULL) { engine_result_ignore(dungeon_game_destroy(host->dungeon_game)); }
        host->dungeon_view = NULL;
        host->dungeon_game = NULL;
        host->has_dungeon = false;
    }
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
    host->tick_count += HOST_U64_ONE;
    if (host->subsystems.has_frame_arena) { engine_result_ignore(frame_arena_begin_frame(&host->subsystems.frame_arena)); }
    if (host->play_state == HOST_PLAY_PLAYING) {
        engine_result_ignore(game_module_update_active(&host->game_modules, dt));
        if (host->has_dungeon && host->is_dungeon_mode) {
            bool restart_req = input_device_is_key_pressed(&host->input_state, PLATFORM_SCANCODE_R);
            engine_result_ignore(dungeon_game_handle_input(host->dungeon_game, &host->input_state));
            engine_result_ignore(dungeon_game_update(host->dungeon_game, dt));
            if (restart_req) { engine_result_ignore(host_play_start(host)); }
        }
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
uint32_t host_get_physics_body_count(const EngineHost *host) { return (host != NULL && host->subsystems.has_world2d) ? host->subsystems.world2d.body_count : HOST_U32_ZERO; }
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
        if (is_down && host->input_state.current_keys[scancode] == (uint8_t)HOST_KEY_UP &&
            host->has_dungeon && host->is_dungeon_mode && host->dungeon_game != NULL) {
            dungeon_menu_handle_key_down(dungeon_game_get_menu(host->dungeon_game), scancode);
        }
        host->input_state.current_keys[scancode] = is_down ? (uint8_t)HOST_KEY_DOWN : (uint8_t)HOST_KEY_UP;
    }
}

bool host_is_key_down(const EngineHost *host, uint32_t scancode)
{
    return (host != NULL && scancode < PLATFORM_SCANCODE_COUNT) &&
           (host->input_state.current_keys[scancode] != (uint8_t)HOST_KEY_UP);
}
