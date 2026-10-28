#include "scene/property_reflection.h"
#include <string.h>

EngineResult property_reflection_registry_init(
    PropertyReflectionRegistry *registry,
    Allocator *allocator)
{
    if (registry == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    registry->allocator = allocator;
    registry->count = SCENE_COUNT_ZERO;

    for (size_t i = SCENE_INDEX_ZERO; i < SCENE_MAX_REGISTERED_COMPONENTS; i += SCENE_STEP_ONE) {
        registry->descriptors[i].component_type_name = NULL;
        registry->descriptors[i].schema_version = SCENE_COUNT_ZERO;
        registry->descriptors[i].component_size_bytes = SCENE_COUNT_ZERO;
        registry->descriptors[i].component_alignment_bytes = SCENE_COUNT_ZERO;
        registry->descriptors[i].fields = NULL;
        registry->descriptors[i].field_count = SCENE_COUNT_ZERO;
        registry->type_ids[i] = ECS_INVALID_COMPONENT_TYPE_ID;
    }

    return ENGINE_RESULT_OK;
}

EngineResult property_reflection_registry_shutdown(
    PropertyReflectionRegistry *registry)
{
    if (registry == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    registry->count = SCENE_COUNT_ZERO;
    registry->allocator = NULL;
    return ENGINE_RESULT_OK;
}

EngineResult property_reflection_register(
    PropertyReflectionRegistry *registry,
    ComponentTypeId type_id,
    const ComponentReflectionDesc *desc)
{
    if (registry == NULL || desc == NULL || desc->component_type_name == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    if (registry->count >= SCENE_MAX_REGISTERED_COMPONENTS) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }

    for (size_t i = SCENE_INDEX_ZERO; i < registry->count; i += SCENE_STEP_ONE) {
        if (registry->type_ids[i] == type_id) {
            registry->descriptors[i] = *desc;
            return ENGINE_RESULT_OK;
        }
        if (strcmp(registry->descriptors[i].component_type_name, desc->component_type_name) == SCENE_STR_EQUAL) {
            registry->descriptors[i] = *desc;
            registry->type_ids[i] = type_id;
            return ENGINE_RESULT_OK;
        }
    }

    size_t index = registry->count;
    registry->descriptors[index] = *desc;
    registry->type_ids[index] = type_id;
    registry->count += SCENE_STEP_ONE;

    return ENGINE_RESULT_OK;
}

const ComponentReflectionDesc *property_reflection_find_by_type_id(
    const PropertyReflectionRegistry *registry,
    ComponentTypeId type_id)
{
    if (registry == NULL) {
        return NULL;
    }

    for (size_t i = SCENE_INDEX_ZERO; i < registry->count; i += SCENE_STEP_ONE) {
        if (registry->type_ids[i] == type_id) {
            return &registry->descriptors[i];
        }
    }

    return NULL;
}

const ComponentReflectionDesc *property_reflection_find_by_name(
    const PropertyReflectionRegistry *registry,
    const char *component_type_name)
{
    if (registry == NULL || component_type_name == NULL) {
        return NULL;
    }

    for (size_t i = SCENE_INDEX_ZERO; i < registry->count; i += SCENE_STEP_ONE) {
        if (strcmp(registry->descriptors[i].component_type_name, component_type_name) == SCENE_STR_EQUAL) {
            return &registry->descriptors[i];
        }
    }

    return NULL;
}

ComponentTypeId property_reflection_find_type_id_by_name(
    const PropertyReflectionRegistry *registry,
    const char *component_type_name)
{
    if (registry == NULL || component_type_name == NULL) {
        return ECS_INVALID_COMPONENT_TYPE_ID;
    }

    for (size_t i = SCENE_INDEX_ZERO; i < registry->count; i += SCENE_STEP_ONE) {
        if (registry->descriptors[i].component_type_name != NULL &&
            strcmp(registry->descriptors[i].component_type_name, component_type_name) == SCENE_STR_EQUAL) {
            return registry->type_ids[i];
        }
    }

    return ECS_INVALID_COMPONENT_TYPE_ID;
}

ComponentTypeId property_reflection_get_type_id_by_index(
    const PropertyReflectionRegistry *registry,
    size_t index)
{
    if (registry == NULL || index >= registry->count) {
        return ECS_INVALID_COMPONENT_TYPE_ID;
    }

    return registry->type_ids[index];
}

const ComponentReflectionDesc *property_reflection_get_desc_by_index(
    const PropertyReflectionRegistry *registry,
    size_t index)
{
    if (registry == NULL || index >= registry->count) {
        return NULL;
    }

    return &registry->descriptors[index];
}

size_t property_reflection_get_count(
    const PropertyReflectionRegistry *registry)
{
    if (registry == NULL) {
        return SCENE_COUNT_ZERO;
    }

    return registry->count;
}
