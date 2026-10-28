#include "ecs/ecs_world.h"
#include <string.h>

EngineResult ecs_world_init(
    EcsWorld *world,
    Allocator *allocator,
    size_t initial_entity_capacity)
{
    if (world == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    world->allocator = allocator;
    world->component_count = ECS_COUNT_ZERO;
    memset(world->component_registered, ECS_FLAG_DEAD, sizeof(world->component_registered));

    return ecs_entity_pool_init(&world->entity_pool, allocator, initial_entity_capacity);
}

void ecs_world_cleanup(EcsWorld *world)
{
    if (world == NULL) {
        return;
    }
    for (size_t i = ECS_COUNT_ZERO; i < world->component_count; i += ECS_STEP_ONE) {
        if (world->component_registered[i]) {
            ecs_sparse_set_cleanup(&world->sparse_sets[i]);
            world->component_registered[i] = false;
        }
    }
    ecs_entity_pool_cleanup(&world->entity_pool);
    world->component_count = ECS_COUNT_ZERO;
    world->allocator = NULL;
}

EngineResult ecs_world_register_component(
    EcsWorld *world,
    const ComponentDescriptor *desc,
    ComponentTypeId *out_type_id)
{
    if (world == NULL || desc == NULL || out_type_id == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (world->component_count >= ECS_MAX_COMPONENTS) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }

    ComponentTypeId type_id = (ComponentTypeId)world->component_count;
    EngineResult res = ecs_sparse_set_init(
        &world->sparse_sets[type_id],
        world->allocator,
        desc->size,
        desc->alignment,
        ECS_INITIAL_DENSE_CAPACITY);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }

    world->descriptors[type_id] = *desc;
    world->component_registered[type_id] = true;
    world->component_count += ECS_STEP_ONE;
    *out_type_id = type_id;

    return ENGINE_RESULT_OK;
}

EngineResult ecs_world_spawn(
    EcsWorld *world,
    EntityId *out_entity)
{
    if (world == NULL || out_entity == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return ecs_entity_pool_spawn(&world->entity_pool, out_entity);
}

EngineResult ecs_world_despawn(
    EcsWorld *world,
    EntityId entity)
{
    if (world == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!ecs_world_is_alive(world, entity)) {
        return ENGINE_RESULT_ERR_STALE_HANDLE;
    }

    for (size_t i = ECS_COUNT_ZERO; i < world->component_count; i += ECS_STEP_ONE) {
        if (world->component_registered[i] && ecs_sparse_set_has(&world->sparse_sets[i], entity)) {
            engine_result_ignore(ecs_sparse_set_remove(&world->sparse_sets[i], entity));
        }
    }

    return ecs_entity_pool_despawn(&world->entity_pool, entity);
}

bool ecs_world_is_alive(
    const EcsWorld *world,
    EntityId entity)
{
    if (world == NULL) {
        return false;
    }
    return ecs_entity_pool_is_alive(&world->entity_pool, entity);
}

EngineResult ecs_world_attach(
    EcsWorld *world,
    EntityId entity,
    ComponentTypeId type_id,
    const void *component_data)
{
    if (world == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!ecs_world_is_alive(world, entity)) {
        return ENGINE_RESULT_ERR_STALE_HANDLE;
    }
    if (type_id >= world->component_count || !world->component_registered[type_id]) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    return ecs_sparse_set_add(&world->sparse_sets[type_id], entity, component_data);
}

EngineResult ecs_world_detach(
    EcsWorld *world,
    EntityId entity,
    ComponentTypeId type_id)
{
    if (world == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!ecs_world_is_alive(world, entity)) {
        return ENGINE_RESULT_ERR_STALE_HANDLE;
    }
    if (type_id >= world->component_count || !world->component_registered[type_id]) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    return ecs_sparse_set_remove(&world->sparse_sets[type_id], entity);
}

bool ecs_world_has(
    const EcsWorld *world,
    EntityId entity,
    ComponentTypeId type_id)
{
    if (world == NULL || !ecs_world_is_alive(world, entity)) {
        return false;
    }
    if (type_id >= world->component_count || !world->component_registered[type_id]) {
        return false;
    }
    return ecs_sparse_set_has(&world->sparse_sets[type_id], entity);
}

const void *ecs_world_get(
    const EcsWorld *world,
    EntityId entity,
    ComponentTypeId type_id)
{
    if (!ecs_world_has(world, entity, type_id)) {
        return NULL;
    }
    return ecs_sparse_set_get(&world->sparse_sets[type_id], entity);
}

void *ecs_world_get_mut(
    EcsWorld *world,
    EntityId entity,
    ComponentTypeId type_id)
{
    if (!ecs_world_has(world, entity, type_id)) {
        return NULL;
    }
    return ecs_sparse_set_get_mut(&world->sparse_sets[type_id], entity);
}

const EcsSparseSet *ecs_world_get_sparse_set(
    const EcsWorld *world,
    ComponentTypeId type_id)
{
    if (world == NULL || type_id >= world->component_count || !world->component_registered[type_id]) {
        return NULL;
    }
    return &world->sparse_sets[type_id];
}

size_t ecs_world_entity_count(const EcsWorld *world)
{
    if (world == NULL) {
        return ECS_COUNT_ZERO;
    }
    return ecs_entity_pool_active_count(&world->entity_pool);
}

size_t ecs_world_component_count(const EcsWorld *world)
{
    if (world == NULL) {
        return ECS_COUNT_ZERO;
    }
    return world->component_count;
}
