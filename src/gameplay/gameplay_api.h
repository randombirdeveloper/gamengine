#ifndef GAMEPLAY_GAMEPLAY_API_H
#define GAMEPLAY_GAMEPLAY_API_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "ecs/ecs_world.h"
#include "gameplay/gameplay_api_defs.h"
#include "math/transform3d.h"
#include "math/vec3.h"

ENGINE_NODISCARD EngineResult gameplay_entity_set_position(
    EcsWorld *world,
    ComponentTypeId transform_type_id,
    EntityId entity,
    Vec3 position);

ENGINE_NODISCARD EngineResult gameplay_entity_get_position(
    const EcsWorld *world,
    ComponentTypeId transform_type_id,
    EntityId entity,
    Vec3 *out_position);

ENGINE_NODISCARD EngineResult gameplay_entity_translate(
    EcsWorld *world,
    ComponentTypeId transform_type_id,
    EntityId entity,
    Vec3 delta);

ENGINE_NODISCARD EngineResult gameplay_raycast_simple(
    const EcsWorld *world,
    ComponentTypeId transform_type_id,
    Vec3 origin,
    Vec3 direction,
    float max_dist,
    GameplayRaycastResult *out_result);

float gameplay_distance(
    Vec3 a,
    Vec3 b);

#endif
