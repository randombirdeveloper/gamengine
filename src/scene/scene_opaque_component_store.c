#include "scene/scene_opaque_component_store.h"
#include <string.h>
#include "core/core_defs.h"

EngineResult scene_opaque_store_init(SceneOpaqueComponentStore *store)
{
    if (store == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    store->count = SCENE_OPAQUE_COUNT_ZERO;
    return ENGINE_RESULT_OK;
}

EngineResult scene_opaque_store_add(
    SceneOpaqueComponentStore *store,
    uint32_t entity_id,
    const char *type_name,
    const char *json_data,
    size_t json_len)
{
    if (store == NULL || type_name == NULL || json_data == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (store->count >= SCENE_OPAQUE_MAX_ENTRIES) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    size_t type_len = strlen(type_name);
    if (type_len >= SCENE_OPAQUE_TYPE_NAME_MAX || json_len >= SCENE_OPAQUE_PAYLOAD_MAX) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    SceneOpaqueComponentEntry *entry = &store->entries[store->count];
    entry->entity_local_id = entity_id;
    memcpy(entry->type_name, type_name, type_len);
    entry->type_name[type_len] = CHAR_NULL_TERMINATOR;
    memcpy(entry->json_data, json_data, json_len);
    entry->json_data[json_len] = CHAR_NULL_TERMINATOR;
    entry->json_len = json_len;
    store->count += SCENE_OPAQUE_COUNT_ONE;
    return ENGINE_RESULT_OK;
}

uint32_t scene_opaque_store_count(const SceneOpaqueComponentStore *store)
{
    return (store != NULL) ? store->count : SCENE_OPAQUE_COUNT_ZERO;
}

const SceneOpaqueComponentEntry *scene_opaque_store_get(
    const SceneOpaqueComponentStore *store,
    uint32_t index)
{
    if (store == NULL || index >= store->count) { return NULL; }
    return &store->entries[index];
}

const SceneOpaqueComponentEntry *scene_opaque_store_find_by_entity(
    const SceneOpaqueComponentStore *store,
    uint32_t entity_id,
    uint32_t match_index)
{
    if (store == NULL) { return NULL; }
    uint32_t matches = SCENE_OPAQUE_COUNT_ZERO;
    for (uint32_t i = SCENE_OPAQUE_COUNT_ZERO; i < store->count; i += SCENE_OPAQUE_STEP_ONE) {
        if (store->entries[i].entity_local_id == entity_id) {
            if (matches == match_index) {
                return &store->entries[i];
            }
            matches += SCENE_OPAQUE_COUNT_ONE;
        }
    }
    return NULL;
}
