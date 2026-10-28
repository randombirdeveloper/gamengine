#ifndef ECS_ECS_QUERY_H
#define ECS_ECS_QUERY_H

#include "ecs/ecs_defs.h"
#include "ecs/ecs_world.h"

typedef struct EcsQuery {
    const EcsWorld *world;
    ComponentTypeId include_types[ECS_QUERY_MAX_INCLUDES];
    size_t include_count;
    ComponentTypeId exclude_types[ECS_QUERY_MAX_EXCLUDES];
    size_t exclude_count;
    const EcsSparseSet *driver_set;
    size_t current_dense_index;
} EcsQuery;

ENGINE_NODISCARD EngineResult ecs_query_init(
    EcsQuery *query,
    const EcsWorld *world,
    const ComponentTypeId *include_ids,
    size_t include_count,
    const ComponentTypeId *exclude_ids,
    size_t exclude_count);

bool ecs_query_next(
    EcsQuery *query,
    EntityId *out_entity);

size_t ecs_query_driver_count(const EcsQuery *query);

#endif
