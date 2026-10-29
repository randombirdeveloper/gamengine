#ifndef SCENE_SCENE_COMMANDS_H
#define SCENE_SCENE_COMMANDS_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "ecs/ecs_world.h"
#include "scene/scene_commands_defs.h"

ENGINE_NODISCARD EngineResult scene_cmd_spawn_entity(
    EcsWorld *world,
    ComponentTypeId transform_type_id,
    const Transform3D *initial_transform,
    EntityId *out_entity);

ENGINE_NODISCARD EngineResult scene_cmd_despawn_entity(
    EcsWorld *world,
    EntityId entity);

ENGINE_NODISCARD EngineResult scene_cmd_set_transform(
    EcsWorld *world,
    ComponentTypeId transform_type_id,
    EntityId entity,
    const Transform3D *new_transform,
    Transform3D *out_old_transform);

ENGINE_NODISCARD EngineResult scene_cmd_reparent(
    EcsWorld *world,
    ComponentTypeId hier_type_id,
    EntityId entity,
    EntityId new_parent,
    EntityId *out_old_parent);

ENGINE_NODISCARD EngineResult scene_cmd_duplicate(
    EcsWorld *world,
    ComponentTypeId transform_type_id,
    ComponentTypeId hier_type_id,
    EntityId source_entity,
    EntityId *out_duplicate);

#endif
