#include "ecs/ecs_sparse_set.h"
#include <string.h>

EngineResult ecs_sparse_set_init(
    EcsSparseSet *set,
    Allocator *allocator,
    size_t component_size,
    size_t component_alignment,
    size_t initial_capacity)
{
    if (set == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    size_t cap = (initial_capacity == ECS_COUNT_ZERO) ? ECS_INITIAL_DENSE_CAPACITY : initial_capacity;
    set->allocator = allocator;
    set->component_size = component_size;
    set->component_alignment = component_alignment;
    set->dense_capacity = cap;
    set->dense_count = ECS_COUNT_ZERO;
    set->page_count = ECS_COUNT_ZERO;
    set->sparse_pages = NULL;
    set->dense_data = NULL;

    void *dense_ent_mem = NULL;
    EngineResult res = allocator_alloc_array_zeroed(
        allocator,
        cap,
        sizeof(EntityId),
        ECS_ALIGN_ENTITY,
        &dense_ent_mem);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    set->dense_entities = (EntityId *)dense_ent_mem;

    if (component_size > ECS_COUNT_ZERO) {
        size_t align = (component_alignment > ECS_COUNT_ZERO) ? component_alignment : ECS_ALIGN_U8;
        void *dense_data_mem = NULL;
        res = allocator_alloc_array_zeroed(
            allocator,
            cap,
            component_size,
            align,
            &dense_data_mem);
        if (res != ENGINE_RESULT_OK) {
            engine_result_ignore(allocator_free(allocator, set->dense_entities, cap * sizeof(EntityId)));
            set->dense_entities = NULL;
            return res;
        }
        set->dense_data = (uint8_t *)dense_data_mem;
    }

    return ENGINE_RESULT_OK;
}

void ecs_sparse_set_cleanup(EcsSparseSet *set)
{
    if (set == NULL || set->allocator == NULL) {
        return;
    }
    if (set->sparse_pages != NULL) {
        for (size_t i = ECS_COUNT_ZERO; i < set->page_count; i += ECS_STEP_ONE) {
            if (set->sparse_pages[i] != NULL) {
                engine_result_ignore(allocator_free(set->allocator, set->sparse_pages[i], ECS_PAGE_SIZE * sizeof(uint32_t)));
            }
        }
        engine_result_ignore(allocator_free(set->allocator, set->sparse_pages, set->page_count * sizeof(uint32_t *)));
        set->sparse_pages = NULL;
    }
    if (set->dense_entities != NULL) {
        engine_result_ignore(allocator_free(set->allocator, set->dense_entities, set->dense_capacity * sizeof(EntityId)));
        set->dense_entities = NULL;
    }
    if (set->dense_data != NULL) {
        engine_result_ignore(allocator_free(set->allocator, set->dense_data, set->dense_capacity * set->component_size));
        set->dense_data = NULL;
    }
    set->dense_count = ECS_COUNT_ZERO;
    set->dense_capacity = ECS_COUNT_ZERO;
    set->page_count = ECS_COUNT_ZERO;
    set->allocator = NULL;
}

static EngineResult ensure_sparse_page(EcsSparseSet *set, size_t page_index)
{
    if (page_index >= set->page_count) {
        size_t new_page_count = page_index + ECS_STEP_ONE;
        void *new_pages = NULL;
        EngineResult res = allocator_realloc(
            set->allocator,
            set->sparse_pages,
            set->page_count * sizeof(uint32_t *),
            new_page_count * sizeof(uint32_t *),
            ECS_ALIGN_PTR,
            &new_pages);
        if (res != ENGINE_RESULT_OK) {
            return res;
        }
        set->sparse_pages = (uint32_t **)new_pages;
        size_t added = new_page_count - set->page_count;
        memset(set->sparse_pages + set->page_count, ECS_FLAG_DEAD, added * sizeof(uint32_t *));
        set->page_count = new_page_count;
    }

    if (set->sparse_pages[page_index] == NULL) {
        void *page_mem = NULL;
        EngineResult res = allocator_alloc(
            set->allocator,
            ECS_PAGE_SIZE * sizeof(uint32_t),
            ECS_ALIGN_U32,
            &page_mem);
        if (res != ENGINE_RESULT_OK) {
            return res;
        }
        uint32_t *page = (uint32_t *)page_mem;
        for (size_t i = ECS_COUNT_ZERO; i < ECS_PAGE_SIZE; i += ECS_STEP_ONE) {
            page[i] = ECS_SPARSE_NONE;
        }
        set->sparse_pages[page_index] = page;
    }

    return ENGINE_RESULT_OK;
}

static EngineResult grow_dense_capacity(EcsSparseSet *set)
{
    size_t old_cap = set->dense_capacity;
    size_t new_cap = old_cap * ECS_GROWTH_FACTOR;
    void *new_entities = NULL;
    EngineResult res = allocator_alloc_array_zeroed(set->allocator, new_cap, sizeof(EntityId), ECS_ALIGN_ENTITY, &new_entities);
    if (res != ENGINE_RESULT_OK) { return res; }
    void *new_data = NULL;
    if (set->component_size > ECS_COUNT_ZERO) {
        size_t align = (set->component_alignment > ECS_COUNT_ZERO) ? set->component_alignment : ECS_ALIGN_U8;
        res = allocator_alloc_array_zeroed(set->allocator, new_cap, set->component_size, align, &new_data);
        if (res != ENGINE_RESULT_OK) {
            engine_result_ignore(allocator_free(set->allocator, new_entities, new_cap * sizeof(EntityId)));
            return res;
        }
        if (set->dense_data != NULL && set->dense_count > ECS_COUNT_ZERO) {
            memcpy(new_data, set->dense_data, set->dense_count * set->component_size);
        }
        if (set->dense_data != NULL) { engine_result_ignore(allocator_free(set->allocator, set->dense_data, old_cap * set->component_size)); }
        set->dense_data = (uint8_t *)new_data;
    }
    if (set->dense_entities != NULL && set->dense_count > ECS_COUNT_ZERO) {
        memcpy(new_entities, set->dense_entities, set->dense_count * sizeof(EntityId));
    }
    if (set->dense_entities != NULL) { engine_result_ignore(allocator_free(set->allocator, set->dense_entities, old_cap * sizeof(EntityId))); }
    set->dense_entities = (EntityId *)new_entities;
    set->dense_capacity = new_cap;
    return ENGINE_RESULT_OK;
}

bool ecs_sparse_set_has(const EcsSparseSet *set, EntityId entity)
{
    if (set == NULL || set->sparse_pages == NULL) {
        return false;
    }
    size_t page_index = entity.index >> ECS_PAGE_SHIFT;
    if (page_index >= set->page_count) {
        return false;
    }
    uint32_t *page = set->sparse_pages[page_index];
    if (page == NULL) {
        return false;
    }
    uint32_t slot = page[entity.index & ECS_PAGE_MASK];
    if (slot == ECS_SPARSE_NONE || slot >= set->dense_count) {
        return false;
    }
    return entity_id_equal(set->dense_entities[slot], entity);
}

EngineResult ecs_sparse_set_add(
    EcsSparseSet *set,
    EntityId entity,
    const void *component_data)
{
    if (set == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    size_t page_index = entity.index >> ECS_PAGE_SHIFT;
    size_t page_offset = entity.index & ECS_PAGE_MASK;

    if (ecs_sparse_set_has(set, entity)) {
        uint32_t slot = set->sparse_pages[page_index][page_offset];
        if (component_data != NULL && set->component_size > ECS_COUNT_ZERO) {
            memcpy(set->dense_data + (slot * set->component_size), component_data, set->component_size);
        }
        return ENGINE_RESULT_OK;
    }

    EngineResult res = ensure_sparse_page(set, page_index);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    if (set->dense_count >= set->dense_capacity) {
        res = grow_dense_capacity(set);
        if (res != ENGINE_RESULT_OK) {
            return res;
        }
    }

    uint32_t slot = (uint32_t)set->dense_count;
    set->dense_entities[slot] = entity;
    if (component_data != NULL && set->component_size > ECS_COUNT_ZERO) {
        memcpy(set->dense_data + (slot * set->component_size), component_data, set->component_size);
    }
    set->sparse_pages[page_index][page_offset] = slot;
    set->dense_count += ECS_STEP_ONE;

    return ENGINE_RESULT_OK;
}

EngineResult ecs_sparse_set_remove(
    EcsSparseSet *set,
    EntityId entity)
{
    if (set == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!ecs_sparse_set_has(set, entity)) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }

    size_t page_index = entity.index >> ECS_PAGE_SHIFT;
    size_t page_offset = entity.index & ECS_PAGE_MASK;
    uint32_t slot = set->sparse_pages[page_index][page_offset];
    uint32_t last_slot = (uint32_t)(set->dense_count - ECS_STEP_ONE);

    if (slot != last_slot) {
        EntityId last_entity = set->dense_entities[last_slot];
        set->dense_entities[slot] = last_entity;
        if (set->component_size > ECS_COUNT_ZERO) {
            memcpy(
                set->dense_data + (slot * set->component_size),
                set->dense_data + (last_slot * set->component_size),
                set->component_size);
        }
        size_t last_page = last_entity.index >> ECS_PAGE_SHIFT;
        size_t last_offset = last_entity.index & ECS_PAGE_MASK;
        set->sparse_pages[last_page][last_offset] = slot;
    }

    set->sparse_pages[page_index][page_offset] = ECS_SPARSE_NONE;
    set->dense_count -= ECS_STEP_ONE;

    return ENGINE_RESULT_OK;
}

void *ecs_sparse_set_get_mut(EcsSparseSet *set, EntityId entity)
{
    if (!ecs_sparse_set_has(set, entity) || set->dense_data == NULL) {
        return NULL;
    }
    size_t page_index = entity.index >> ECS_PAGE_SHIFT;
    size_t page_offset = entity.index & ECS_PAGE_MASK;
    uint32_t slot = set->sparse_pages[page_index][page_offset];
    return set->dense_data + (slot * set->component_size);
}

const void *ecs_sparse_set_get(const EcsSparseSet *set, EntityId entity)
{
    return ecs_sparse_set_get_mut((EcsSparseSet *)set, entity);
}

size_t ecs_sparse_set_dense_count(const EcsSparseSet *set)
{
    return (set != NULL) ? set->dense_count : ECS_COUNT_ZERO;
}

const EntityId *ecs_sparse_set_dense_entities(const EcsSparseSet *set)
{
    return (set != NULL) ? set->dense_entities : NULL;
}

void *ecs_sparse_set_dense_data(const EcsSparseSet *set)
{
    return (set != NULL) ? set->dense_data : NULL;
}
