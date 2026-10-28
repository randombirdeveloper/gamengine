#include "ecs/ecs_query.h"
#include <string.h>

EngineResult ecs_query_init(
    EcsQuery *query,
    const EcsWorld *world,
    const ComponentTypeId *include_ids,
    size_t include_count,
    const ComponentTypeId *exclude_ids,
    size_t exclude_count)
{
    if (query == NULL || world == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (include_ids == NULL || include_count == ECS_COUNT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (include_count > ECS_QUERY_MAX_INCLUDES || exclude_count > ECS_QUERY_MAX_EXCLUDES) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }

    query->world = world;
    query->include_count = include_count;
    query->exclude_count = exclude_count;
    query->current_dense_index = ECS_COUNT_ZERO;
    query->driver_set = NULL;

    for (size_t i = ECS_COUNT_ZERO; i < include_count; i += ECS_STEP_ONE) {
        query->include_types[i] = include_ids[i];
    }
    for (size_t i = ECS_COUNT_ZERO; i < exclude_count; i += ECS_STEP_ONE) {
        query->exclude_types[i] = exclude_ids[i];
    }

    size_t min_dense = SIZE_MAX;
    const EcsSparseSet *best_set = NULL;

    for (size_t i = ECS_COUNT_ZERO; i < include_count; i += ECS_STEP_ONE) {
        const EcsSparseSet *set = ecs_world_get_sparse_set(world, include_ids[i]);
        if (set == NULL) {
            return ENGINE_RESULT_ERR_NOT_FOUND;
        }
        size_t count = ecs_sparse_set_dense_count(set);
        if (count < min_dense) {
            min_dense = count;
            best_set = set;
        }
    }

    query->driver_set = best_set;
    return ENGINE_RESULT_OK;
}

bool ecs_query_next(
    EcsQuery *query,
    EntityId *out_entity)
{
    if (query == NULL || query->driver_set == NULL || out_entity == NULL) {
        return false;
    }

    size_t total = ecs_sparse_set_dense_count(query->driver_set);
    const EntityId *driver_entities = ecs_sparse_set_dense_entities(query->driver_set);

    while (query->current_dense_index < total) {
        EntityId candidate = driver_entities[query->current_dense_index];
        query->current_dense_index += ECS_STEP_ONE;

        if (!ecs_world_is_alive(query->world, candidate)) {
            continue;
        }

        bool match = true;
        for (size_t i = ECS_COUNT_ZERO; i < query->include_count; i += ECS_STEP_ONE) {
            if (!ecs_world_has(query->world, candidate, query->include_types[i])) {
                match = false;
                break;
            }
        }
        if (!match) {
            continue;
        }

        bool excluded = false;
        for (size_t i = ECS_COUNT_ZERO; i < query->exclude_count; i += ECS_STEP_ONE) {
            if (ecs_world_has(query->world, candidate, query->exclude_types[i])) {
                excluded = true;
                break;
            }
        }
        if (excluded) {
            continue;
        }

        *out_entity = candidate;
        return true;
    }

    return false;
}

size_t ecs_query_driver_count(const EcsQuery *query)
{
    if (query == NULL || query->driver_set == NULL) {
        return ECS_COUNT_ZERO;
    }
    return ecs_sparse_set_dense_count(query->driver_set);
}
