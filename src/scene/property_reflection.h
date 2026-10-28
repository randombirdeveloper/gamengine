#ifndef SCENE_PROPERTY_REFLECTION_H
#define SCENE_PROPERTY_REFLECTION_H

#include "core/engine_result.h"
#include "ecs/ecs_defs.h"
#include "memory/allocator.h"
#include "scene/scene_defs.h"

typedef struct PropertyReflectionRegistry {
    Allocator *allocator;
    ComponentReflectionDesc descriptors[SCENE_MAX_REGISTERED_COMPONENTS];
    ComponentTypeId type_ids[SCENE_MAX_REGISTERED_COMPONENTS];
    size_t count;
} PropertyReflectionRegistry;

EngineResult property_reflection_registry_init(
    PropertyReflectionRegistry *registry,
    Allocator *allocator);

EngineResult property_reflection_registry_shutdown(
    PropertyReflectionRegistry *registry);

EngineResult property_reflection_register(
    PropertyReflectionRegistry *registry,
    ComponentTypeId type_id,
    const ComponentReflectionDesc *desc);

const ComponentReflectionDesc *property_reflection_find_by_type_id(
    const PropertyReflectionRegistry *registry,
    ComponentTypeId type_id);

const ComponentReflectionDesc *property_reflection_find_by_name(
    const PropertyReflectionRegistry *registry,
    const char *component_type_name);

ComponentTypeId property_reflection_find_type_id_by_name(
    const PropertyReflectionRegistry *registry,
    const char *component_type_name);

ComponentTypeId property_reflection_get_type_id_by_index(
    const PropertyReflectionRegistry *registry,
    size_t index);

const ComponentReflectionDesc *property_reflection_get_desc_by_index(
    const PropertyReflectionRegistry *registry,
    size_t index);

size_t property_reflection_get_count(
    const PropertyReflectionRegistry *registry);

#endif
