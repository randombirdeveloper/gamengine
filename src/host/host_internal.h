#ifndef HOST_HOST_INTERNAL_H
#define HOST_HOST_INTERNAL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/engine_bootstrap.h"
#include "core/engine_game_runtime.h"
#include "core/engine_subsystems.h"
#include "core/game_module.h"
#include "editor/editor_history.h"
#include "ecs/ecs_world.h"
#include "host/engine_host.h"
#include "host/host_defs.h"
#include "host/host_log.h"
#include "input/input_device_state.h"
#include "log/log_context.h"
#include "memory/allocator.h"
#include "memory/os_memory_backend.h"
#include "scene/scene_manager.h"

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
    EngineGameRuntime *game_runtime;
    InputDeviceState input_state;
    HostLogSinkState *log_sink_state;
    LogSink log_sink;
    char last_error[HOST_MAX_ERROR_LEN];
    uint64_t tick_count;
    uint64_t changes;
    HostPlayState play_state;
    bool is_initialized;
    bool has_bootstrap;
    bool has_subsystems;
    bool has_scene_mgr;
    bool has_history;
    bool has_log_sink;
    bool is_game_mode;
    float fixed_dt;
    float last_dt;
};

EcsWorld *host_internal_get_ecs_world(EngineHost *host);
SceneManager *host_internal_get_scene_manager(EngineHost *host);
EditorHistory *host_internal_get_history(EngineHost *host);
EngineBootstrap *host_internal_get_bootstrap(EngineHost *host);
EngineSubsystems *host_internal_get_subsystems(EngineHost *host);

#endif
