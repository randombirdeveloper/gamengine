#ifndef PHYSICS_PHYSICS_2D_WORLD_2D_H
#define PHYSICS_PHYSICS_2D_WORLD_2D_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "ecs/ecs_world.h"
#include "math/ray3.h"
#include "memory/allocator.h"
#include "physics/common/collision_layers.h"
#include "physics/common/raycast_hit.h"
#include "physics/physics_2d/broadphase_grid_2d.h"
#include "physics/physics_2d/collider_2d_component.h"
#include "physics/physics_2d/narrowphase_2d.h"
#include "physics/physics_2d/physics_2d_defs.h"

typedef struct World2D {
    Allocator *allocator;
    const CollisionMatrix *collision_matrix;
    Vec2 gravity;
    float cell_size;
    uint32_t velocity_iterations;
    uint32_t position_iterations;
    RigidBody2DComponent bodies[PHYSICS_2D_MAX_BODIES];
    Collider2DComponent colliders[PHYSICS_2D_MAX_BODIES];
    bool body_active[PHYSICS_2D_MAX_BODIES];
    uint32_t body_count;
    BroadphaseGrid2D broadphase;
    ContactManifold2D contacts[PHYSICS_2D_MAX_CONTACTS];
    uint32_t contact_count;
    TriggerEvent2D triggers[PHYSICS_2D_MAX_TRIGGERS];
    uint32_t trigger_count;
} World2D;

ENGINE_NODISCARD EngineResult world_2d_init(
    World2D *world,
    Allocator *allocator,
    const CollisionMatrix *matrix,
    Vec2 gravity);

ENGINE_NODISCARD EngineResult world_2d_cleanup(
    World2D *world);

ENGINE_NODISCARD EngineResult world_2d_add_body(
    World2D *world,
    const RigidBody2DComponent *body,
    const Collider2DComponent *collider,
    uint32_t *out_body_idx);

ENGINE_NODISCARD EngineResult world_2d_remove_body(
    World2D *world,
    uint32_t body_idx);

ENGINE_NODISCARD EngineResult world_2d_get_body(
    World2D *world,
    uint32_t body_idx,
    RigidBody2DComponent **out_body);

ENGINE_NODISCARD EngineResult world_2d_get_collider(
    World2D *world,
    uint32_t body_idx,
    Collider2DComponent **out_collider);

ENGINE_NODISCARD EngineResult world_2d_step(
    World2D *world,
    float dt);

ENGINE_NODISCARD EngineResult world_2d_raycast(
    const World2D *world,
    Ray3 ray,
    float max_dist,
    CollisionMask mask,
    PhysicsRayHit3D *out_hit);

ENGINE_NODISCARD EngineResult world_2d_sync_to_ecs(
    const World2D *world,
    EcsWorld *ecs,
    ComponentTypeId transform_type);

ENGINE_NODISCARD EngineResult world_2d_sync_from_ecs(
    World2D *world,
    const EcsWorld *ecs,
    ComponentTypeId transform_type);

ENGINE_NODISCARD EngineResult world_2d_get_triggers(
    const World2D *world,
    const TriggerEvent2D **out_triggers,
    uint32_t *out_count);

#endif
