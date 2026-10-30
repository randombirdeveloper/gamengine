#include "host/host_play.h"
#include "core/core_defs.h"

EngineResult host_play_start(EngineHost *host)
{
    if (host == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    host_set_play_state(host, HOST_PLAY_PLAYING);
    return ENGINE_RESULT_OK;
}

EngineResult host_play_pause(EngineHost *host)
{
    if (host == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    host_set_play_state(host, HOST_PLAY_PAUSED);
    return ENGINE_RESULT_OK;
}

EngineResult host_play_step(EngineHost *host)
{
    if (host == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return host_tick(host, HOST_DEFAULT_FIXED_DT_SEC);
}

EngineResult host_play_stop(EngineHost *host)
{
    if (host == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    host_set_play_state(host, HOST_PLAY_STOPPED);
    return ENGINE_RESULT_OK;
}

HostPlayState host_play_get_state(const EngineHost *host)
{
    return (host != NULL) ? host_get_play_state(host) : HOST_PLAY_STOPPED;
}

bool host_play_is_playing(const EngineHost *host)
{
    return (host != NULL) && (host_get_play_state(host) == HOST_PLAY_PLAYING);
}
