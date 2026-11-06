#include "host/host_play.h"
#include "core/core_defs.h"
#include "host/host_internal.h"
#include "math/transform3d.h"
#include "physics/common/physics_ecs_bridge.h"
#include "physics/physics_2d/collider_2d_component.h"
#include "platform/platform_defs.h"

static void apply_ecs_player_input(EngineHost *host, EngineSubsystems *sub, float dt)
{
    float move_x = HOST_F32_ZERO;
    if (host_is_key_down(host, PLATFORM_SCANCODE_A) || host_is_key_down(host, PLATFORM_SCANCODE_LEFT)) {
        move_x -= HOST_F32_ONE;
    }
    if (host_is_key_down(host, PLATFORM_SCANCODE_D) || host_is_key_down(host, PLATFORM_SCANCODE_RIGHT)) {
        move_x += HOST_F32_ONE;
    }
    float move_y = HOST_F32_ZERO;
    if (host_is_key_down(host, PLATFORM_SCANCODE_W) || host_is_key_down(host, PLATFORM_SCANCODE_UP)) {
        move_y += HOST_F32_ONE;
    }
    if (host_is_key_down(host, PLATFORM_SCANCODE_S) || host_is_key_down(host, PLATFORM_SCANCODE_DOWN)) {
        move_y -= HOST_F32_ONE;
    }
    bool jump = host_is_key_down(host, PLATFORM_SCANCODE_SPACE) ||
                host_is_key_down(host, PLATFORM_SCANCODE_W) ||
                host_is_key_down(host, PLATFORM_SCANCODE_UP);
    engine_subsystems_step_2d_player(sub, move_x, move_y, jump, dt);
}

void host_play_tick_simulation(EngineHost *host, float delta_time_seconds)
{
    if (host == NULL || host_get_play_state(host) != HOST_PLAY_PLAYING) {
        return;
    }
    EngineSubsystems *sub = host_internal_get_subsystems(host);
    EcsWorld *world = host_internal_get_ecs_world(host);
    if (sub != NULL && world != NULL && sub->has_ecs) {
        apply_ecs_player_input(host, sub, delta_time_seconds);
        if (sub->has_world2d) {
            engine_result_ignore(physics_ecs_bridge_step_2d(&sub->world2d, world, sub->transform_type, delta_time_seconds));
        }
        if (sub->has_world3d) {
            engine_result_ignore(physics_ecs_bridge_step_3d(&sub->world3d, world, sub->transform_type, delta_time_seconds));
        }
    }
}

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
    HostPlayState prev_state = host_get_play_state(host);
    host_set_play_state(host, HOST_PLAY_PLAYING);
    EngineResult res = host_tick(host, host_get_fixed_dt(host));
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
