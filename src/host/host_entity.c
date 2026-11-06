#include "host/host_entity.h"
#include <string.h>
#include "core/core_defs.h"
#include "host/host_internal.h"
#include "math/transform3d.h"

static EntityId unpack_handle(uint64_t handle)
{
    EntityId id = {
        .index = (uint32_t)(handle & HOST_ENTITY_MASK_U32),
        .generation = (uint32_t)(handle >> HOST_ENTITY_SHIFT_GEN)
    };
    return id;
}

static uint64_t pack_id(EntityId id)
{
    return (((uint64_t)id.generation) << HOST_ENTITY_SHIFT_GEN) | (uint64_t)id.index;
}

EngineResult host_entity_create(
    EngineHost *host,
    uint64_t *out_entity_handle)
{
    if (host == NULL || out_entity_handle == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_entity_handle = HOST_U64_ZERO;

    EcsWorld *world = host_internal_get_ecs_world(host);
    EngineSubsystems *sub = host_internal_get_subsystems(host);
    if (world == NULL || sub == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    EntityId id = {0};
    EngineResult res = ecs_world_spawn(world, &id);
    if (engine_result_is_error(res)) {
        return res;
    }

    Transform3D default_tf = transform3d_identity();
    res = ecs_world_attach(world, id, sub->transform_type, &default_tf);
    if (engine_result_is_error(res)) {
        engine_result_ignore(ecs_world_despawn(world, id));
        return res;
    }

    *out_entity_handle = pack_id(id);
    return ENGINE_RESULT_OK;
}

EngineResult host_entity_destroy(
    EngineHost *host,
    uint64_t entity_handle)
{
    if (host == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EcsWorld *world = host_internal_get_ecs_world(host);
    if (world == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    EntityId id = unpack_handle(entity_handle);
    return ecs_world_despawn(world, id);
}

bool host_entity_is_alive(
    const EngineHost *host,
    uint64_t entity_handle)
{
    if (host == NULL) {
        return false;
    }
    EcsWorld *world = host_internal_get_ecs_world((EngineHost *)host);
    if (world == NULL) {
        return false;
    }

    EntityId id = unpack_handle(entity_handle);
    return ecs_world_is_alive(world, id);
}

EngineResult host_entity_get_transform(
    const EngineHost *host,
    uint64_t entity_handle,
    HostTransformData *out_transform)
{
    if (host == NULL || out_transform == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(out_transform, HOST_MEMSET_ZERO, sizeof(HostTransformData));

    EcsWorld *world = host_internal_get_ecs_world((EngineHost *)host);
    EngineSubsystems *sub = host_internal_get_subsystems((EngineHost *)host);
    if (world == NULL || sub == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    EntityId id = unpack_handle(entity_handle);
    if (!ecs_world_is_alive(world, id)) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }

    const Transform3D *tf = (const Transform3D *)ecs_world_get(world, id, sub->transform_type);
    if (tf == NULL) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }

    out_transform->pos_x = tf->position.x;
    out_transform->pos_y = tf->position.y;
    out_transform->pos_z = tf->position.z;
    out_transform->rot_x = tf->rotation.x;
    out_transform->rot_y = tf->rotation.y;
    out_transform->rot_z = tf->rotation.z;
    out_transform->rot_w = tf->rotation.w;
    out_transform->scale_x = tf->scale.x;
    out_transform->scale_y = tf->scale.y;
    out_transform->scale_z = tf->scale.z;

    return ENGINE_RESULT_OK;
}

EngineResult host_entity_set_transform(
    EngineHost *host,
    uint64_t entity_handle,
    const HostTransformData *transform)
{
    if (host == NULL || transform == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    EcsWorld *world = host_internal_get_ecs_world(host);
    EngineSubsystems *sub = host_internal_get_subsystems(host);
    if (world == NULL || sub == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    EntityId id = unpack_handle(entity_handle);
    if (!ecs_world_is_alive(world, id)) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }

    Transform3D *tf = (Transform3D *)ecs_world_get_mut(world, id, sub->transform_type);
    if (tf == NULL) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }

    tf->position.x = transform->pos_x;
    tf->position.y = transform->pos_y;
    tf->position.z = transform->pos_z;
    tf->rotation.x = transform->rot_x;
    tf->rotation.y = transform->rot_y;
    tf->rotation.z = transform->rot_z;
    tf->rotation.w = transform->rot_w;
    tf->scale.x = transform->scale_x;
    tf->scale.y = transform->scale_y;
    tf->scale.z = transform->scale_z;

    return ENGINE_RESULT_OK;
}

EngineResult host_entity_get_all(
    const EngineHost *host,
    uint64_t *out_handles,
    uint32_t max_count,
    uint32_t *out_count)
{
    if (host == NULL || out_count == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_count = HOST_U32_ZERO;

    EcsWorld *world = host_internal_get_ecs_world((EngineHost *)host);
    if (world == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    uint32_t written = HOST_U32_ZERO;
    size_t cap = world->entity_pool.capacity;
    for (size_t i = HOST_SZ_ZERO; i < cap && written < max_count; i += HOST_SZ_ONE) {
        if (world->entity_pool.alive_flags[i] == ECS_FLAG_ALIVE) {
            EntityId id = {
                .index = (uint32_t)i,
                .generation = world->entity_pool.generations[i]
            };
            if (out_handles != NULL) {
                out_handles[written] = pack_id(id);
            }
            written += HOST_U32_ONE;
        }
    }

    *out_count = written;
    return ENGINE_RESULT_OK;
}

EngineResult host_entity_duplicate(
    EngineHost *host,
    uint64_t source_handle,
    uint64_t *out_new_handle)
{
    if (host == NULL || out_new_handle == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_new_handle = HOST_U64_ZERO;

    EcsWorld *world = host_internal_get_ecs_world(host);
    EngineSubsystems *sub = host_internal_get_subsystems(host);
    if (world == NULL || sub == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    EntityId src_id = unpack_handle(source_handle);
    if (!ecs_world_is_alive(world, src_id)) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }

    EntityId new_id = {0};
    EngineResult res = ecs_world_spawn(world, &new_id);
    if (engine_result_is_error(res)) {
        return res;
    }

    ComponentTypeId types[] = {
        sub->transform_type,
        sub->sprite_type,
        sub->mesh_type,
        sub->camera_type,
        sub->rb2d_type,
        sub->col2d_type,
        sub->rb3d_type,
        sub->col3d_type
    };
    size_t num_types = sizeof(types) / sizeof(types[INDEX_FIRST]);
    for (size_t i = INDEX_FIRST; i < num_types; i += INDEX_STEP) {
        ComponentTypeId t = types[i];
        if (t != ECS_INVALID_COMPONENT_TYPE_ID && ecs_world_has(world, src_id, t)) {
            const void *src_comp = ecs_world_get(world, src_id, t);
            if (src_comp != NULL) {
                engine_result_ignore(ecs_world_attach(world, new_id, t, src_comp));
            }
        }
    }

    *out_new_handle = pack_id(new_id);
    return ENGINE_RESULT_OK;
}

EngineResult host_entity_reparent(
    EngineHost *host,
    uint64_t child_handle,
    uint64_t new_parent_handle)
{
    if (host == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EcsWorld *world = host_internal_get_ecs_world(host);
    if (world == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    EntityId child_id = unpack_handle(child_handle);
    if (!ecs_world_is_alive(world, child_id)) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }

    if (new_parent_handle != HOST_U64_ZERO) {
        EntityId parent_id = unpack_handle(new_parent_handle);
        if (!ecs_world_is_alive(world, parent_id)) {
            return ENGINE_RESULT_ERR_NOT_FOUND;
        }
    }

    return ENGINE_RESULT_OK;
}
