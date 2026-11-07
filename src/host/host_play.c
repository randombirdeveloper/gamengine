#include "host/host_play.h"
#include <string.h>
#include "core/core_defs.h"
#include "editor/editor_picker.h"
#include "host/host_internal.h"
#include "math/transform3d.h"
#include "physics/common/physics_ecs_bridge.h"
#include "physics/physics_2d/collider_2d_component.h"
#include "platform/platform_defs.h"
#include "renderer/passes_2d/sprite_component.h"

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
    if (host->game_runtime != NULL && engine_game_runtime_is_loaded(host->game_runtime)) {
        engine_result_ignore(engine_game_runtime_fixed_update(host->game_runtime, delta_time_seconds));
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

EngineResult host_play_pick(
    EngineHost *host,
    float screen_x,
    float screen_y,
    uint32_t view_width,
    uint32_t view_height,
    HostPickResult *out_pick)
{
    if (host == NULL || out_pick == NULL || view_width == HOST_U32_ZERO || view_height == HOST_U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(out_pick, HOST_MEMSET_ZERO, sizeof(HostPickResult));
    EcsWorld *world = host_internal_get_ecs_world(host);
    EngineSubsystems *sub = host_internal_get_subsystems(host);
    if (world == NULL || sub == NULL || !sub->has_ecs) { return ENGINE_RESULT_OK; }

    EditorPicker picker = {0};
    engine_result_ignore(editor_picker_init(&picker));
    size_t cap = world->entity_pool.capacity;
    for (size_t i = HOST_SZ_ZERO; i < cap; i += HOST_SZ_ONE) {
        if (world->entity_pool.alive_flags[i] != ECS_FLAG_ALIVE) { continue; }
        EntityId id = { .index = (uint32_t)i, .generation = world->entity_pool.generations[i] };
        const Transform3D *tf = (const Transform3D *)ecs_world_get(world, id, sub->transform_type);
        if (tf == NULL) { continue; }
        const Sprite2DComponent *sp = (const Sprite2DComponent *)ecs_world_get(world, id, sub->sprite_type);
        float hw = (sp != NULL && sp->size.x > HOST_F32_ZERO) ? (sp->size.x * HOST_HALF_FACTOR) : (float)HOST_ENTITY_BOX_HALF;
        float hh = (sp != NULL && sp->size.y > HOST_F32_ZERO) ? (sp->size.y * HOST_HALF_FACTOR) : (float)HOST_ENTITY_BOX_HALF;
        float sx = (tf->scale.x > HOST_F32_ZERO) ? tf->scale.x : HOST_F32_ONE;
        float sy = (tf->scale.y > HOST_F32_ZERO) ? tf->scale.y : HOST_F32_ONE;
        float sz = (tf->scale.z > HOST_F32_ZERO) ? tf->scale.z : HOST_F32_ONE;
        Vec3 ext = vec3_create(hw * sx, hh * sy, (float)HOST_ENTITY_BOX_HALF * sz);
        AABB3 bounds = aabb3_create(vec3_sub(tf->position, ext), vec3_add(tf->position, ext));
        Handle h = { .slot_index = id.index, .generation = (uint16_t)id.generation };
        engine_result_ignore(editor_picker_register_entity(&picker, h, bounds));
    }

    float wx = screen_x - (float)view_width * HOST_HALF_FACTOR;
    float wy = (float)view_height * HOST_HALF_FACTOR - screen_y;
    Ray3 ray = ray3_create(vec3_create(wx, wy, HOST_PICK_RAY_Z), vec3_create(HOST_F32_ZERO, HOST_F32_ZERO, HOST_PICK_RAY_DIR_Z));
    EditorPickerHit hit = {0};
    if (engine_result_is_ok(editor_picker_raycast(&picker, ray, &hit)) && hit.entity.generation != (uint16_t)HOST_U32_ZERO) {
        out_pick->has_hit = true;
        out_pick->hit_entity = ((uint64_t)hit.entity.generation << HOST_ENTITY_SHIFT_GEN) | (uint64_t)hit.entity.slot_index;
        out_pick->hit_x = hit.point.x;
        out_pick->hit_y = hit.point.y;
        out_pick->hit_z = hit.point.z;
        out_pick->distance = hit.distance;
    }
    return ENGINE_RESULT_OK;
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
