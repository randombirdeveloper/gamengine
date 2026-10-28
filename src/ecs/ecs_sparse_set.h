#ifndef ECS_ECS_SPARSE_SET_H
#define ECS_ECS_SPARSE_SET_H

#include "ecs/ecs_defs.h"

typedef struct EcsSparseSet {
    uint32_t **sparse_pages;
    size_t page_count;
    EntityId *dense_entities;
    uint8_t *dense_data;
    size_t dense_count;
    size_t dense_capacity;
    size_t component_size;
    size_t component_alignment;
    Allocator *allocator;
} EcsSparseSet;

ENGINE_NODISCARD EngineResult ecs_sparse_set_init(
    EcsSparseSet *set,
    Allocator *allocator,
    size_t component_size,
    size_t component_alignment,
    size_t initial_capacity);

void ecs_sparse_set_cleanup(EcsSparseSet *set);

bool ecs_sparse_set_has(const EcsSparseSet *set, EntityId entity);

ENGINE_NODISCARD EngineResult ecs_sparse_set_add(
    EcsSparseSet *set,
    EntityId entity,
    const void *component_data);

ENGINE_NODISCARD EngineResult ecs_sparse_set_remove(
    EcsSparseSet *set,
    EntityId entity);

const void *ecs_sparse_set_get(const EcsSparseSet *set, EntityId entity);
void *ecs_sparse_set_get_mut(EcsSparseSet *set, EntityId entity);

size_t ecs_sparse_set_dense_count(const EcsSparseSet *set);
const EntityId *ecs_sparse_set_dense_entities(const EcsSparseSet *set);
void *ecs_sparse_set_dense_data(const EcsSparseSet *set);

#endif
