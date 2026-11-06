#ifndef SCENE_SCENE_OPAQUE_COMPONENT_STORE_H
#define SCENE_SCENE_OPAQUE_COMPONENT_STORE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "scene/scene_opaque_component_store_defs.h"

typedef struct SceneOpaqueComponentEntry {
    uint32_t entity_local_id;
    char type_name[SCENE_OPAQUE_TYPE_NAME_MAX];
    char json_data[SCENE_OPAQUE_PAYLOAD_MAX];
    size_t json_len;
} SceneOpaqueComponentEntry;

typedef struct SceneOpaqueComponentStore {
    SceneOpaqueComponentEntry entries[SCENE_OPAQUE_MAX_ENTRIES];
    uint32_t count;
} SceneOpaqueComponentStore;

ENGINE_NODISCARD EngineResult scene_opaque_store_init(
    SceneOpaqueComponentStore *store);

ENGINE_NODISCARD EngineResult scene_opaque_store_add(
    SceneOpaqueComponentStore *store,
    uint32_t entity_id,
    const char *type_name,
    const char *json_data,
    size_t json_len);

ENGINE_NODISCARD uint32_t scene_opaque_store_count(
    const SceneOpaqueComponentStore *store);

ENGINE_NODISCARD const SceneOpaqueComponentEntry *scene_opaque_store_get(
    const SceneOpaqueComponentStore *store,
    uint32_t index);

ENGINE_NODISCARD const SceneOpaqueComponentEntry *scene_opaque_store_find_by_entity(
    const SceneOpaqueComponentStore *store,
    uint32_t entity_id,
    uint32_t match_index);

#endif
