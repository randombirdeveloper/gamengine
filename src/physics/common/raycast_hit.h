#ifndef PHYSICS_COMMON_RAYCAST_HIT_H
#define PHYSICS_COMMON_RAYCAST_HIT_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "physics/common/physics_common_defs.h"

ENGINE_NODISCARD EngineResult physics_ray_hit_init(
    PhysicsRayHit3D *hit);

ENGINE_NODISCARD EngineResult physics_ray_hit_create(
    EntityId entity,
    Vec3 point,
    Vec3 normal,
    float distance,
    float fraction,
    uint32_t layer_index,
    bool is_trigger,
    PhysicsRayHit3D *out_hit);

bool physics_ray_hit_is_valid(
    const PhysicsRayHit3D *hit);

ENGINE_NODISCARD EngineResult physics_ray_hit_sort_by_distance(
    PhysicsRayHit3D *hits,
    uint32_t count);

#endif
