#include "renderer/core/material_cache.h"
#include <string.h>
#include "core/hash_fnv1a.h"

EngineResult material_cache_init(MaterialCache *cache, Allocator *allocator, uint32_t capacity)
{
    if (cache == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (capacity == RENDER_MATERIAL_INDEX_ZERO) {
        capacity = RENDER_MATERIAL_CACHE_INITIAL_CAPACITY;
    }

    MaterialEntry *entries = NULL;
    EngineResult alloc_res = allocator_alloc_array_zeroed(
        allocator,
        (size_t)capacity,
        sizeof(MaterialEntry),
        _Alignof(MaterialEntry),
        (void **)&entries
    );
    if (engine_result_is_error(alloc_res)) {
        return alloc_res;
    }

    cache->allocator = allocator;
    cache->entries = entries;
    cache->count = RENDER_MATERIAL_INDEX_ZERO;
    cache->capacity = capacity;

    return ENGINE_RESULT_OK;
}

EngineResult material_cache_cleanup(MaterialCache *cache)
{
    if (cache == NULL) {
        return ENGINE_RESULT_OK;
    }
    if (cache->entries != NULL && cache->allocator != NULL) {
        size_t alloc_bytes = (size_t)cache->capacity * sizeof(MaterialEntry);
        EngineResult free_res = allocator_free(cache->allocator, cache->entries, alloc_bytes);
        if (engine_result_is_error(free_res)) {
            return free_res;
        }
    }
    cache->entries = NULL;
    cache->allocator = NULL;
    cache->count = RENDER_MATERIAL_INDEX_ZERO;
    cache->capacity = RENDER_MATERIAL_INDEX_ZERO;

    return ENGINE_RESULT_OK;
}

EngineResult material_cache_get_or_create(MaterialCache *cache, const MaterialStateDesc *desc, uint32_t *out_material_id)
{
    if (cache == NULL || desc == NULL || out_material_id == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    uint64_t hash = hash_fnv1a64_bytes(desc, sizeof(MaterialStateDesc));

    for (uint32_t i = RENDER_MATERIAL_INDEX_ZERO; i < cache->count; ++i) {
        if (cache->entries[i].hash == hash &&
            memcmp(&cache->entries[i].desc, desc, sizeof(MaterialStateDesc)) == RENDER_INT_ZERO) {
            *out_material_id = cache->entries[i].id;
            return ENGINE_RESULT_OK;
        }
    }

    if (cache->count >= cache->capacity) {
        uint32_t new_cap = cache->capacity * RENDER_MATERIAL_CACHE_GROWTH_FACTOR;
        size_t old_bytes = (size_t)cache->capacity * sizeof(MaterialEntry);
        size_t new_bytes = (size_t)new_cap * sizeof(MaterialEntry);

        MaterialEntry *new_entries = NULL;
        EngineResult realloc_res = allocator_realloc(
            cache->allocator,
            cache->entries,
            old_bytes,
            new_bytes,
            _Alignof(MaterialEntry),
            (void **)&new_entries
        );
        if (engine_result_is_error(realloc_res)) {
            return realloc_res;
        }
        cache->entries = new_entries;
        cache->capacity = new_cap;
    }

    uint32_t new_id = cache->count;
    cache->entries[new_id].desc = *desc;
    cache->entries[new_id].id = new_id;
    cache->entries[new_id].hash = hash;
    cache->count += RENDER_INT_ONE;

    *out_material_id = new_id;
    return ENGINE_RESULT_OK;
}

EngineResult material_cache_get(const MaterialCache *cache, uint32_t material_id, MaterialStateDesc *out_desc)
{
    if (cache == NULL || out_desc == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (material_id >= cache->count) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }

    *out_desc = cache->entries[material_id].desc;
    return ENGINE_RESULT_OK;
}

uint32_t material_cache_count(const MaterialCache *cache)
{
    if (cache == NULL) {
        return RENDER_MATERIAL_INDEX_ZERO;
    }
    return cache->count;
}
