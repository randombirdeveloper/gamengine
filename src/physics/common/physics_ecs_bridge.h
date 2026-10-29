#ifndef PHYSICS_COMMON_PHYSICS_ECS_BRIDGE_H
#define PHYSICS_COMMON_PHYSICS_ECS_BRIDGE_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "ecs/ecs_world.h"
#include "physics/common/physics_ecs_bridge_defs.h"
#include "physics/physics_2d/world_2d.h"
#include "physics/physics_3d/world_3d.h"

ENGINE_NODISCARD EngineResult physics_ecs_bridge_step_2d(
    World2D *world,
    EcsWorld *ecs,
    ComponentTypeId transform_type,
    float dt);

ENGINE_NODISCARD EngineResult physics_ecs_bridge_step_3d(
    World3D *world,
    EcsWorld *ecs,
    ComponentTypeId transform_type,
    float dt);

#endif
