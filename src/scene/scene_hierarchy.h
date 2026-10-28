#ifndef SCENE_SCENE_HIERARCHY_H
#define SCENE_SCENE_HIERARCHY_H

#include "core/engine_result.h"
#include "ecs/ecs_world.h"
#include "memory/allocator.h"
#include "scene/scene_defs.h"

EngineResult scene_hierarchy_attach_child(
    EcsWorld *world,
    ComponentTypeId hierarchy_type_id,
    EntityId parent,
    EntityId child);

EngineResult scene_hierarchy_detach_child(
    EcsWorld *world,
    ComponentTypeId hierarchy_type_id,
    EntityId child);

EngineResult scene_hierarchy_propagate_transforms(
    EcsWorld *world,
    ComponentTypeId hierarchy_type_id,
    ComponentTypeId transform_type_id,
    ComponentTypeId world_transform_type_id,
    Allocator *scratch_allocator);

#endif
