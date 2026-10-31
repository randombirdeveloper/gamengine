#include "host/host_play.h"
#include "core/core_defs.h"
#include "core/string_view.h"
#include "game/dungeon_game.h"
#include "game/dungeon_scene_bridge.h"
#include "game/dungeon_scene_bridge_defs.h"
#include "math/transform3d.h"
#include "physics/common/physics_ecs_bridge.h"
#include "physics/physics_2d/collider_2d_component.h"
#include "platform/platform_defs.h"

static void apply_ecs_player_input(EngineHost *host, EcsWorld *world, EngineSubsystems *sub, float dt)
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

    bool found_dynamic = false;
    size_t cap = world->entity_pool.capacity;
    for (size_t i = HOST_SZ_ZERO; i < cap; i += HOST_SZ_ONE) {
        if (world->entity_pool.alive_flags[i] != ECS_FLAG_ALIVE) {
            continue;
        }
        EntityId id = { .index = (uint32_t)i, .generation = world->entity_pool.generations[i] };
        RigidBody2DComponent *rb = (RigidBody2DComponent *)ecs_world_get_mut(world, id, sub->rb2d_type);
        if (rb != NULL && rb->type == BODY_TYPE_2D_DYNAMIC) {
            if (!found_dynamic) {
                found_dynamic = true;
                rb->linear_velocity.x = move_x * HOST_PLAYER_MOVE_SPEED;
                if (jump && rb->linear_velocity.y >= -HOST_JUMP_VEL_THRESHOLD && rb->linear_velocity.y <= HOST_JUMP_VEL_THRESHOLD) {
                    rb->linear_velocity.y = HOST_PLAYER_JUMP_SPEED;
                }
            } else if (rb->linear_velocity.x == HOST_F32_ZERO) {
                rb->linear_velocity.x = -HOST_PLAYER_MOVE_SPEED * HOST_HALF_FACTOR;
            }
        }
    }

    if (!found_dynamic && (move_x != HOST_F32_ZERO || move_y != HOST_F32_ZERO)) {
        for (size_t i = HOST_SZ_ZERO; i < cap; i += HOST_SZ_ONE) {
            if (world->entity_pool.alive_flags[i] != ECS_FLAG_ALIVE) {
                continue;
            }
            EntityId id = { .index = (uint32_t)i, .generation = world->entity_pool.generations[i] };
            if (ecs_world_has(world, id, sub->camera_type)) {
                continue;
            }
            Transform3D *tf = (Transform3D *)ecs_world_get_mut(world, id, sub->transform_type);
            if (tf != NULL) {
                tf->position.x += move_x * HOST_PLAYER_MOVE_SPEED * dt;
                tf->position.y += move_y * HOST_PLAYER_MOVE_SPEED * dt;
                break;
            }
        }
    }
}

static void sync_dungeon_hero_to_ecs(EngineHost *host)
{
    DungeonGame *dg = (DungeonGame *)host_get_dungeon_game(host);
    EcsWorld *world = host_get_ecs_world(host);
    EngineSubsystems *sub = host_get_subsystems(host);
    if (dg == NULL || world == NULL || sub == NULL) {
        return;
    }
    size_t cap = world->entity_pool.capacity;
    Transform3D *fallback_tf = NULL;
    for (size_t i = HOST_SZ_ZERO; i < cap; i += HOST_SZ_ONE) {
        if (world->entity_pool.alive_flags[i] != ECS_FLAG_ALIVE) {
            continue;
        }
        EntityId id = { .index = (uint32_t)i, .generation = world->entity_pool.generations[i] };
        if (ecs_world_has(world, id, sub->camera_type)) {
            continue;
        }
        Transform3D *tf = (Transform3D *)ecs_world_get_mut(world, id, sub->transform_type);
        if (tf == NULL) {
            continue;
        }
        if (fallback_tf == NULL) {
            fallback_tf = tf;
        }
        if (ecs_world_has(world, id, sub->rb2d_type)) {
            fallback_tf = tf;
            break;
        }
    }
    if (fallback_tf != NULL) {
        fallback_tf->position.x = dg->player.position.x - DUNGEON_SCENE_CENTER_X;
        fallback_tf->position.y = DUNGEON_SCENE_CENTER_Y - dg->player.position.y;
    }
}

void host_play_tick_simulation(EngineHost *host, float delta_time_seconds)
{
    if (host == NULL || host_get_play_state(host) != HOST_PLAY_PLAYING) {
        return;
    }
    EngineSubsystems *sub = host_get_subsystems(host);
    EcsWorld *world = host_get_ecs_world(host);
    if (sub != NULL && world != NULL && sub->has_ecs) {
        if (!host_is_dungeon_mode(host)) {
            sub->world2d.gravity.y = HOST_PIXEL_GRAVITY_Y;
            apply_ecs_player_input(host, world, sub, delta_time_seconds);
            if (sub->has_world2d) {
                engine_result_ignore(physics_ecs_bridge_step_2d(&sub->world2d, world, sub->transform_type, delta_time_seconds));
            }
        }
        if (sub->has_world3d) {
            engine_result_ignore(physics_ecs_bridge_step_3d(&sub->world3d, world, sub->transform_type, delta_time_seconds));
        }
    }
    if (host_is_dungeon_mode(host)) {
        sync_dungeon_hero_to_ecs(host);
    }
}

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
