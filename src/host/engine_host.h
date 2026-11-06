#ifndef HOST_ENGINE_HOST_H
#define HOST_ENGINE_HOST_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_export_defs.h"
#include "core/engine_result.h"
#include "host/host_defs.h"
#include "host/host_log.h"
#include "memory/allocator.h"

typedef struct HostConfig {
    const char *project_path;
    uint32_t viewport_width;
    uint32_t viewport_height;
    bool is_headless;
} HostConfig;

typedef struct EngineHost EngineHost;

ENGINE_API ENGINE_NODISCARD uint32_t host_abi_version(void);

ENGINE_API ENGINE_NODISCARD EngineResult host_create(
    const HostConfig *config,
    Allocator *optional_allocator,
    EngineHost **out_host);

ENGINE_API EngineResult host_destroy(
    EngineHost *host);

ENGINE_API ENGINE_NODISCARD EngineResult host_tick(
    EngineHost *host,
    float delta_time_seconds);

ENGINE_API void host_set_log_callback(
    EngineHost *host,
    HostLogCallback callback,
    void *user_data);

ENGINE_API const char *host_last_error(
    const EngineHost *host);

ENGINE_API bool host_is_initialized(
    const EngineHost *host);

ENGINE_API uint64_t host_get_tick_count(
    const EngineHost *host);

ENGINE_API uint64_t host_get_frame_arena_used(
    const EngineHost *host);

ENGINE_API uint64_t host_get_frame_arena_capacity(
    const EngineHost *host);

ENGINE_API uint32_t host_get_physics_body_count(
    const EngineHost *host);

ENGINE_API ENGINE_NODISCARD EngineResult host_project_open(
    EngineHost *host,
    const char *project_path,
    size_t path_len);

ENGINE_API ENGINE_NODISCARD EngineResult host_project_close(
    EngineHost *host);

ENGINE_API ENGINE_NODISCARD EngineResult host_metrics_read(
    const EngineHost *host,
    HostMetrics *out_metrics);

ENGINE_API ENGINE_NODISCARD EngineResult host_change_poll(
    EngineHost *host,
    uint64_t *out_change_flags);

ENGINE_API ENGINE_NODISCARD EngineResult host_input_submit(
    EngineHost *host,
    const HostInputEvent *event);

ENGINE_API ENGINE_NODISCARD EngineResult host_pick(
    EngineHost *host,
    float screen_x,
    float screen_y,
    uint32_t view_width,
    uint32_t view_height,
    HostPickResult *out_pick);

ENGINE_API HostPlayState host_get_play_state(
    const EngineHost *host);

ENGINE_API void host_set_play_state(
    EngineHost *host,
    HostPlayState state);

ENGINE_API void *host_get_game_instance(
    EngineHost *host);

ENGINE_API bool host_is_game_mode(
    const EngineHost *host);

ENGINE_API void host_set_game_mode(
    EngineHost *host,
    bool is_game);

ENGINE_API void host_input_key(
    EngineHost *host,
    uint32_t scancode,
    bool is_down);

ENGINE_API bool host_is_key_down(
    const EngineHost *host,
    uint32_t scancode);

ENGINE_API float host_get_fixed_dt(
    const EngineHost *host);

ENGINE_API void host_set_fixed_dt(
    EngineHost *host,
    float fixed_dt);

#endif
