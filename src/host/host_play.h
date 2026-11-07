#ifndef HOST_HOST_PLAY_H
#define HOST_HOST_PLAY_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_export_defs.h"
#include "core/engine_result.h"
#include "host/engine_host.h"
#include "host/host_defs.h"

ENGINE_API ENGINE_NODISCARD EngineResult host_play_start(
    EngineHost *host);

ENGINE_API ENGINE_NODISCARD EngineResult host_play_pause(
    EngineHost *host);

ENGINE_API ENGINE_NODISCARD EngineResult host_play_step(
    EngineHost *host);

ENGINE_API ENGINE_NODISCARD EngineResult host_play_stop(
    EngineHost *host);

ENGINE_API HostPlayState host_play_get_state(
    const EngineHost *host);

ENGINE_API bool host_play_is_playing(
    const EngineHost *host);

void host_play_tick_simulation(
    EngineHost *host,
    float delta_time_seconds);

EngineResult host_play_pick(
    EngineHost *host,
    float screen_x,
    float screen_y,
    uint32_t view_width,
    uint32_t view_height,
    HostPickResult *out_pick);

#endif
