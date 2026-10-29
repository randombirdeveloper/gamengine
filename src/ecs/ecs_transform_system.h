#ifndef ECS_ECS_TRANSFORM_SYSTEM_H
#define ECS_ECS_TRANSFORM_SYSTEM_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "ecs/ecs_transform_system_defs.h"
#include "ecs/ecs_world.h"

ENGINE_NODISCARD EngineResult ecs_transform_system_update(
    EcsWorld *world,
    ComponentTypeId transform_type);

#endif
