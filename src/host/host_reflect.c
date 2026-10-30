#include "host/host_reflect.h"
#include <string.h>
#include "core/core_defs.h"

static EntityId unpack_handle(uint64_t handle)
{
    EntityId id = {
        .index = (uint32_t)(handle & HOST_ENTITY_MASK_U32),
        .generation = (uint32_t)(handle >> HOST_ENTITY_SHIFT_GEN)
    };
    return id;
}

uint32_t host_reflect_component_count(const EngineHost *host)
{
    if (host == NULL) {
        return HOST_U32_ZERO;
    }
    SceneManager *mgr = host_get_scene_manager((EngineHost *)host);
    return (mgr != NULL) ? (uint32_t)property_reflection_get_count(&mgr->reflection_registry) : HOST_U32_ZERO;
}

const char *host_reflect_component_name(const EngineHost *host, uint32_t index)
{
    if (host == NULL) {
        return HOST_STR_EMPTY;
    }
    SceneManager *mgr = host_get_scene_manager((EngineHost *)host);
    if (mgr == NULL) {
        return HOST_STR_EMPTY;
    }
    const ComponentReflectionDesc *desc = property_reflection_get_desc_by_index(&mgr->reflection_registry, index);
    return (desc != NULL && desc->component_type_name != NULL) ? desc->component_type_name : HOST_STR_EMPTY;
}

uint32_t host_reflect_field_count(const EngineHost *host, uint32_t component_index)
{
    if (host == NULL) {
        return HOST_U32_ZERO;
    }
    SceneManager *mgr = host_get_scene_manager((EngineHost *)host);
    if (mgr == NULL) {
        return HOST_U32_ZERO;
    }
    const ComponentReflectionDesc *desc = property_reflection_get_desc_by_index(
        &mgr->reflection_registry, component_index);
    return (desc != NULL) ? (uint32_t)desc->field_count : HOST_U32_ZERO;
}

const char *host_reflect_field_name(
    const EngineHost *host,
    uint32_t component_index,
    uint32_t field_index)
{
    if (host == NULL) {
        return HOST_STR_EMPTY;
    }
    SceneManager *mgr = host_get_scene_manager((EngineHost *)host);
    if (mgr == NULL) {
        return HOST_STR_EMPTY;
    }
    const ComponentReflectionDesc *desc = property_reflection_get_desc_by_index(
        &mgr->reflection_registry, component_index);
    if (desc == NULL || field_index >= desc->field_count) {
        return HOST_STR_EMPTY;
    }
    return desc->fields[field_index].field_name;
}

uint32_t host_reflect_field_kind(
    const EngineHost *host,
    uint32_t component_index,
    uint32_t field_index)
{
    if (host == NULL) {
        return HOST_U32_ZERO;
    }
    SceneManager *mgr = host_get_scene_manager((EngineHost *)host);
    if (mgr == NULL) {
        return HOST_U32_ZERO;
    }
    const ComponentReflectionDesc *desc = property_reflection_get_desc_by_index(
        &mgr->reflection_registry, component_index);
    if (desc == NULL || field_index >= desc->field_count) {
        return HOST_U32_ZERO;
    }
    return (uint32_t)desc->fields[field_index].field_kind;
}

bool host_reflect_has_component(
    const EngineHost *host,
    uint64_t entity_handle,
    const char *component_name)
{
    if (host == NULL || component_name == NULL) {
        return false;
    }
    SceneManager *mgr = host_get_scene_manager((EngineHost *)host);
    EcsWorld *world = host_get_ecs_world((EngineHost *)host);
    if (mgr == NULL || world == NULL) {
        return false;
    }

    ComponentTypeId tid = property_reflection_find_type_id_by_name(&mgr->reflection_registry, component_name);
    if (tid == ECS_INVALID_COMPONENT_TYPE_ID) {
        return false;
    }

    EntityId id = unpack_handle(entity_handle);
    return ecs_world_has(world, id, tid);
}

EngineResult host_reflect_add_component(
    EngineHost *host,
    uint64_t entity_handle,
    const char *component_name)
{
    if (host == NULL || component_name == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    SceneManager *mgr = host_get_scene_manager(host);
    EcsWorld *world = host_get_ecs_world(host);
    if (mgr == NULL || world == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    ComponentTypeId tid = property_reflection_find_type_id_by_name(&mgr->reflection_registry, component_name);
    if (tid == ECS_INVALID_COMPONENT_TYPE_ID) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }

    const ComponentReflectionDesc *desc = property_reflection_find_by_type_id(&mgr->reflection_registry, tid);
    if (desc == NULL) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }

    size_t sz = desc->component_size_bytes;
    if (sz > HOST_SCRATCH_COMP_BUFFER_MAX) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }

    uint8_t scratch[HOST_SCRATCH_COMP_BUFFER_MAX];
    memset(scratch, HOST_MEMSET_ZERO, sz);

    EntityId id = unpack_handle(entity_handle);
    return ecs_world_attach(world, id, tid, scratch);
}

EngineResult host_reflect_remove_component(
    EngineHost *host,
    uint64_t entity_handle,
    const char *component_name)
{
    if (host == NULL || component_name == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    SceneManager *mgr = host_get_scene_manager(host);
    EcsWorld *world = host_get_ecs_world(host);
    if (mgr == NULL || world == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    ComponentTypeId tid = property_reflection_find_type_id_by_name(&mgr->reflection_registry, component_name);
    if (tid == ECS_INVALID_COMPONENT_TYPE_ID) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }

    EntityId id = unpack_handle(entity_handle);
    return ecs_world_detach(world, id, tid);
}
