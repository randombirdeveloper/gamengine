#include "host/host_play.h"
#include "core/core_defs.h"
#include "core/string_view.h"
#include "game/dungeon_game.h"
#include "game/dungeon_scene_bridge.h"

EngineResult host_play_start(EngineHost *host)
{
    if (host == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (host_is_dungeon_mode(host)) {
        DungeonGame *dg = (DungeonGame *)host_get_dungeon_game(host);
        EngineBootstrap *boot = host_get_bootstrap(host);
        if (dg != NULL && boot != NULL && boot->allocator != NULL) {
            EngineResult s = dungeon_scene_bridge_load_vfs(dg, &boot->vfs, string_view_from_cstr(HOST_URI_AUTOSAVE_SCENE), boot->allocator);
            if (s != ENGINE_RESULT_OK) {
                engine_result_ignore(dungeon_scene_bridge_load_vfs(dg, &boot->vfs, string_view_from_cstr(HOST_URI_MAIN_SCENE), boot->allocator));
            }
        }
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
    HostPlayState prev_state = host_get_play_state(host);
    host_set_play_state(host, HOST_PLAY_PLAYING);
    EngineResult res = host_tick(host, HOST_DEFAULT_FIXED_DT_SEC);
    host_set_play_state(host, (prev_state == HOST_PLAY_STOPPED) ? HOST_PLAY_PAUSED : prev_state);
    return res;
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
