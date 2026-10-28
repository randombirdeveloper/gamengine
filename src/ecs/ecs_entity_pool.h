#ifndef ECS_ECS_ENTITY_POOL_H
#define ECS_ECS_ENTITY_POOL_H

#include "ecs/ecs_defs.h"

typedef struct EcsEntityPool {
    uint32_t *generations;
    uint32_t *free_indices;
    uint8_t *alive_flags;
    size_t capacity;
    size_t active_count;
    size_t free_count;
    Allocator *allocator;
} EcsEntityPool;

ENGINE_NODISCARD EngineResult ecs_entity_pool_init(
    EcsEntityPool *pool,
    Allocator *allocator,
    size_t initial_capacity);

void ecs_entity_pool_cleanup(EcsEntityPool *pool);

ENGINE_NODISCARD EngineResult ecs_entity_pool_spawn(
    EcsEntityPool *pool,
    EntityId *out_entity);

ENGINE_NODISCARD EngineResult ecs_entity_pool_despawn(
    EcsEntityPool *pool,
    EntityId entity);

bool ecs_entity_pool_is_alive(
    const EcsEntityPool *pool,
    EntityId entity);

size_t ecs_entity_pool_active_count(const EcsEntityPool *pool);
size_t ecs_entity_pool_capacity(const EcsEntityPool *pool);

#endif
