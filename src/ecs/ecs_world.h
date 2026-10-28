#ifndef ECS_ECS_WORLD_H
#define ECS_ECS_WORLD_H

#include "ecs/ecs_defs.h"
#include "ecs/ecs_entity_pool.h"
#include "ecs/ecs_sparse_set.h"

typedef struct EcsWorld {
    EcsEntityPool entity_pool;
    ComponentDescriptor descriptors[ECS_MAX_COMPONENTS];
    EcsSparseSet sparse_sets[ECS_MAX_COMPONENTS];
    bool component_registered[ECS_MAX_COMPONENTS];
    size_t component_count;
    Allocator *allocator;
} EcsWorld;

ENGINE_NODISCARD EngineResult ecs_world_init(
    EcsWorld *world,
    Allocator *allocator,
    size_t initial_entity_capacity);

void ecs_world_cleanup(EcsWorld *world);

ENGINE_NODISCARD EngineResult ecs_world_register_component(
    EcsWorld *world,
    const ComponentDescriptor *desc,
    ComponentTypeId *out_type_id);

ENGINE_NODISCARD EngineResult ecs_world_spawn(
    EcsWorld *world,
    EntityId *out_entity);

ENGINE_NODISCARD EngineResult ecs_world_despawn(
    EcsWorld *world,
    EntityId entity);

bool ecs_world_is_alive(
    const EcsWorld *world,
    EntityId entity);

ENGINE_NODISCARD EngineResult ecs_world_attach(
    EcsWorld *world,
    EntityId entity,
    ComponentTypeId type_id,
    const void *component_data);

ENGINE_NODISCARD EngineResult ecs_world_detach(
    EcsWorld *world,
    EntityId entity,
    ComponentTypeId type_id);

bool ecs_world_has(
    const EcsWorld *world,
    EntityId entity,
    ComponentTypeId type_id);

const void *ecs_world_get(
    const EcsWorld *world,
    EntityId entity,
    ComponentTypeId type_id);

void *ecs_world_get_mut(
    EcsWorld *world,
    EntityId entity,
    ComponentTypeId type_id);

const EcsSparseSet *ecs_world_get_sparse_set(
    const EcsWorld *world,
    ComponentTypeId type_id);

size_t ecs_world_entity_count(const EcsWorld *world);
size_t ecs_world_component_count(const EcsWorld *world);

#endif
