#ifndef PHYSICS_PHYSICS_3D_WORLD_3D_H
#define PHYSICS_PHYSICS_3D_WORLD_3D_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "ecs/ecs_world.h"
#include "math/ray3.h"
#include "math/transform3d.h"
#include "memory/allocator.h"
#include "physics/common/physics_common_defs.h"
#include "physics/physics_3d/broadphase_bvh_3d.h"
#include "physics/physics_3d/collider_3d_component.h"
#include "physics/physics_3d/narrowphase_3d.h"
#include "physics/physics_3d/physics_3d_defs.h"
#include "physics/physics_3d/solver_3d.h"

typedef struct World3D {
    Allocator *allocator;
    Vec3 gravity;
    BroadphaseBvh3D bvh;
    EntityId entities[PHYSICS_3D_MAX_BODIES];
    RigidBody3DComponent bodies[PHYSICS_3D_MAX_BODIES];
    Collider3DComponent colliders[PHYSICS_3D_MAX_BODIES];
    Transform3D transforms[PHYSICS_3D_MAX_BODIES];
    uint32_t body_count;
    ContactManifold3D contacts[PHYSICS_3D_MAX_CONTACTS];
    uint32_t contact_count;
    uint32_t velocity_iterations;
    uint32_t position_iterations;
} World3D;

ENGINE_NODISCARD EngineResult world_3d_init(
    World3D *world,
    Allocator *allocator,
    Vec3 gravity);

EngineResult world_3d_cleanup(
    World3D *world);

ENGINE_NODISCARD EngineResult world_3d_step(
    World3D *world,
    float fixed_dt);

ENGINE_NODISCARD EngineResult world_3d_add_body(
    World3D *world,
    EntityId entity,
    const RigidBody3DComponent *body,
    const Collider3DComponent *collider,
    const Transform3D *transform,
    uint32_t *out_body_index);

ENGINE_NODISCARD EngineResult world_3d_get_transform(
    const World3D *world,
    uint32_t body_index,
    Transform3D *out_transform);

ENGINE_NODISCARD EngineResult world_3d_sync_to_ecs(
    const World3D *world,
    EcsWorld *ecs,
    ComponentTypeId transform_type);

ENGINE_NODISCARD EngineResult world_3d_sync_from_ecs(
    World3D *world,
    const EcsWorld *ecs,
    ComponentTypeId transform_type);

ENGINE_NODISCARD EngineResult world_3d_raycast(
    const World3D *world,
    Ray3 ray,
    float max_dist,
    uint32_t mask,
    PhysicsRayHit3D *out_hit);

uint32_t world_3d_get_contact_count(
    const World3D *world);

#endif
