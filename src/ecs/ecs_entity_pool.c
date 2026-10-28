#include "ecs/ecs_entity_pool.h"
#include <string.h>

EngineResult ecs_entity_pool_init(
    EcsEntityPool *pool,
    Allocator *allocator,
    size_t initial_capacity)
{
    if (pool == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    size_t cap = initial_capacity;
    if (cap == ECS_COUNT_ZERO) {
        cap = ECS_INITIAL_ENTITY_CAPACITY;
    }

    pool->allocator = allocator;
    pool->capacity = cap;
    pool->active_count = ECS_COUNT_ZERO;
    pool->free_count = ECS_COUNT_ZERO;

    void *gen_mem = NULL;
    EngineResult res = allocator_alloc_array_zeroed(
        allocator,
        cap,
        sizeof(uint32_t),
        ECS_ALIGN_U32,
        &gen_mem);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    pool->generations = (uint32_t *)gen_mem;

    void *free_mem = NULL;
    res = allocator_alloc_array_zeroed(
        allocator,
        cap,
        sizeof(uint32_t),
        ECS_ALIGN_U32,
        &free_mem);
    if (res != ENGINE_RESULT_OK) {
        engine_result_ignore(allocator_free(allocator, pool->generations, cap * sizeof(uint32_t)));
        pool->generations = NULL;
        return res;
    }
    pool->free_indices = (uint32_t *)free_mem;

    void *alive_mem = NULL;
    res = allocator_alloc_array_zeroed(
        allocator,
        cap,
        sizeof(uint8_t),
        ECS_ALIGN_U8,
        &alive_mem);
    if (res != ENGINE_RESULT_OK) {
        engine_result_ignore(allocator_free(allocator, pool->free_indices, cap * sizeof(uint32_t)));
        engine_result_ignore(allocator_free(allocator, pool->generations, cap * sizeof(uint32_t)));
        pool->free_indices = NULL;
        pool->generations = NULL;
        return res;
    }
    pool->alive_flags = (uint8_t *)alive_mem;

    return ENGINE_RESULT_OK;
}

void ecs_entity_pool_cleanup(EcsEntityPool *pool)
{
    if (pool == NULL || pool->allocator == NULL) {
        return;
    }
    if (pool->alive_flags != NULL) {
        engine_result_ignore(allocator_free(pool->allocator, pool->alive_flags, pool->capacity * sizeof(uint8_t)));
        pool->alive_flags = NULL;
    }
    if (pool->free_indices != NULL) {
        engine_result_ignore(allocator_free(pool->allocator, pool->free_indices, pool->capacity * sizeof(uint32_t)));
        pool->free_indices = NULL;
    }
    if (pool->generations != NULL) {
        engine_result_ignore(allocator_free(pool->allocator, pool->generations, pool->capacity * sizeof(uint32_t)));
        pool->generations = NULL;
    }
    pool->capacity = ECS_COUNT_ZERO;
    pool->active_count = ECS_COUNT_ZERO;
    pool->free_count = ECS_COUNT_ZERO;
    pool->allocator = NULL;
}

static EngineResult pool_grow(EcsEntityPool *pool)
{
    size_t new_cap = pool->capacity * ECS_GROWTH_FACTOR;

    void *new_gen = NULL;
    EngineResult res = allocator_realloc(
        pool->allocator,
        pool->generations,
        pool->capacity * sizeof(uint32_t),
        new_cap * sizeof(uint32_t),
        ECS_ALIGN_U32,
        &new_gen);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    pool->generations = (uint32_t *)new_gen;

    void *new_free = NULL;
    res = allocator_realloc(
        pool->allocator,
        pool->free_indices,
        pool->capacity * sizeof(uint32_t),
        new_cap * sizeof(uint32_t),
        ECS_ALIGN_U32,
        &new_free);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    pool->free_indices = (uint32_t *)new_free;

    void *new_alive = NULL;
    res = allocator_realloc(
        pool->allocator,
        pool->alive_flags,
        pool->capacity * sizeof(uint8_t),
        new_cap * sizeof(uint8_t),
        ECS_ALIGN_U8,
        &new_alive);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    pool->alive_flags = (uint8_t *)new_alive;

    size_t added = new_cap - pool->capacity;
    memset(pool->alive_flags + pool->capacity, ECS_FLAG_DEAD, added * sizeof(uint8_t));
    memset(pool->generations + pool->capacity, ECS_FLAG_DEAD, added * sizeof(uint32_t));

    pool->capacity = new_cap;
    return ENGINE_RESULT_OK;
}

EngineResult ecs_entity_pool_spawn(
    EcsEntityPool *pool,
    EntityId *out_entity)
{
    if (pool == NULL || out_entity == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    if (pool->free_count > ECS_COUNT_ZERO) {
        pool->free_count -= ECS_STEP_ONE;
        uint32_t index = pool->free_indices[pool->free_count];
        pool->alive_flags[index] = ECS_FLAG_ALIVE;
        out_entity->index = index;
        out_entity->generation = pool->generations[index];
        pool->active_count += ECS_STEP_ONE;
        return ENGINE_RESULT_OK;
    }

    if (pool->active_count >= pool->capacity) {
        EngineResult res = pool_grow(pool);
        if (res != ENGINE_RESULT_OK) {
            return res;
        }
    }

    uint32_t index = (uint32_t)pool->active_count;
    pool->generations[index] = ECS_INITIAL_GENERATION;
    pool->alive_flags[index] = ECS_FLAG_ALIVE;
    out_entity->index = index;
    out_entity->generation = ECS_INITIAL_GENERATION;
    pool->active_count += ECS_STEP_ONE;

    return ENGINE_RESULT_OK;
}

EngineResult ecs_entity_pool_despawn(
    EcsEntityPool *pool,
    EntityId entity)
{
    if (pool == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!ecs_entity_pool_is_alive(pool, entity)) {
        return ENGINE_RESULT_ERR_STALE_HANDLE;
    }

    pool->alive_flags[entity.index] = ECS_FLAG_DEAD;
    pool->generations[entity.index] += ECS_STEP_ONE;
    pool->free_indices[pool->free_count] = entity.index;
    pool->free_count += ECS_STEP_ONE;
    pool->active_count -= ECS_STEP_ONE;

    return ENGINE_RESULT_OK;
}

bool ecs_entity_pool_is_alive(
    const EcsEntityPool *pool,
    EntityId entity)
{
    if (pool == NULL || entity.index >= pool->capacity) {
        return false;
    }
    if (pool->alive_flags[entity.index] != ECS_FLAG_ALIVE) {
        return false;
    }
    return pool->generations[entity.index] == entity.generation;
}

size_t ecs_entity_pool_active_count(const EcsEntityPool *pool)
{
    if (pool == NULL) {
        return ECS_COUNT_ZERO;
    }
    return pool->active_count;
}

size_t ecs_entity_pool_capacity(const EcsEntityPool *pool)
{
    if (pool == NULL) {
        return ECS_COUNT_ZERO;
    }
    return pool->capacity;
}
