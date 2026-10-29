#ifndef PHYSICS_PHYSICS_3D_COLLIDER_3D_COMPONENT_H
#define PHYSICS_PHYSICS_3D_COLLIDER_3D_COMPONENT_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "math/transform3d.h"
#include "physics/physics_3d/physics_3d_defs.h"

typedef struct RigidBody3DComponent {
    BodyType3D type;
    Vec3 linear_velocity;
    Vec3 angular_velocity;
    Vec3 force_accumulator;
    Vec3 torque_accumulator;
    float mass;
    float inv_mass;
    float linear_damping;
    float angular_damping;
    bool use_gravity;
    bool is_sleeping;
} RigidBody3DComponent;

typedef struct Collider3DComponent {
    ColliderShape3D shape;
    Vec3 center_offset;
    Vec3 half_extents;
    float radius;
    float height;
    AABB3 cached_world_bounds;
    float friction;
    float restitution;
    bool is_trigger;
    uint32_t layer_mask;
} Collider3DComponent;

ENGINE_NODISCARD EngineResult rigidbody_3d_init(
    RigidBody3DComponent *body,
    BodyType3D type,
    float mass);

ENGINE_NODISCARD EngineResult rigidbody_3d_apply_force(
    RigidBody3DComponent *body,
    Vec3 force);

ENGINE_NODISCARD EngineResult rigidbody_3d_apply_impulse(
    RigidBody3DComponent *body,
    Vec3 impulse);

ENGINE_NODISCARD EngineResult collider_3d_init_sphere(
    Collider3DComponent *col,
    float radius);

ENGINE_NODISCARD EngineResult collider_3d_init_box(
    Collider3DComponent *col,
    Vec3 half_extents);

ENGINE_NODISCARD EngineResult collider_3d_init_capsule(
    Collider3DComponent *col,
    float radius,
    float height);

ENGINE_NODISCARD EngineResult collider_3d_update_bounds(
    Collider3DComponent *col,
    const Transform3D *transform);

#endif
