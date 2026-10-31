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

static uint8_t *resolve_mutable_field(
    EngineHost *host,
    uint64_t entity_handle,
    const char *component_name,
    const char *field_name,
    size_t write_bytes)
{
    if (host == NULL || component_name == NULL || field_name == NULL || write_bytes == HOST_SZ_ZERO) {
        return NULL;
    }
    SceneManager *mgr = host_get_scene_manager(host);
    EcsWorld *world = host_get_ecs_world(host);
    if (mgr == NULL || world == NULL) {
        return NULL;
    }
    ComponentTypeId tid = property_reflection_find_type_id_by_name(&mgr->reflection_registry, component_name);
    const ComponentReflectionDesc *desc = property_reflection_find_by_type_id(&mgr->reflection_registry, tid);
    if (desc == NULL || desc->fields == NULL) {
        return NULL;
    }
    EntityId id = unpack_handle(entity_handle);
    uint8_t *base = (uint8_t *)ecs_world_get_mut(world, id, tid);
    if (base == NULL) {
        return NULL;
    }
    for (size_t i = HOST_SZ_ZERO; i < desc->field_count; i += HOST_SZ_ONE) {
        const PropertyFieldDesc *f = &desc->fields[i];
        if (f->field_name != NULL && strcmp(f->field_name, field_name) == HOST_MEMSET_ZERO) {
            if (f->byte_offset + write_bytes <= desc->component_size_bytes && write_bytes <= f->byte_size) {
                return base + f->byte_offset;
            }
            return NULL;
        }
    }
    return NULL;
}

EngineResult host_reflect_set_field_floats(
    EngineHost *host,
    uint64_t entity_handle,
    const char *component_name,
    const char *field_name,
    const float *values,
    uint32_t float_count)
{
    if (values == NULL || float_count == HOST_U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t bytes = (size_t)float_count * sizeof(float);
    uint8_t *dst = resolve_mutable_field(host, entity_handle, component_name, field_name, bytes);
    if (dst == NULL) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    memcpy(dst, values, bytes);
    return ENGINE_RESULT_OK;
}

EngineResult host_reflect_set_field_int(
    EngineHost *host,
    uint64_t entity_handle,
    const char *component_name,
    const char *field_name,
    int32_t value)
{
    uint8_t *dst_i32 = resolve_mutable_field(host, entity_handle, component_name, field_name, sizeof(int32_t));
    if (dst_i32 != NULL) {
        memcpy(dst_i32, &value, sizeof(int32_t));
        return ENGINE_RESULT_OK;
    }
    uint8_t *dst_bool = resolve_mutable_field(host, entity_handle, component_name, field_name, sizeof(bool));
    if (dst_bool != NULL) {
        bool bval = (value != HOST_MEMSET_ZERO);
        memcpy(dst_bool, &bval, sizeof(bool));
        return ENGINE_RESULT_OK;
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}
