#ifndef PHYSICS_PHYSICS_2D_COLLIDER_2D_COMPONENT_H
#define PHYSICS_PHYSICS_2D_COLLIDER_2D_COMPONENT_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "math/aabb3.h"
#include "physics/physics_2d/physics_2d_defs.h"

typedef struct RigidBody2DComponent {
    BodyType2D type;
    Vec2 position;
    float rotation;
    Vec2 linear_velocity;
    float angular_velocity;
    Vec2 force;
    float torque;
    float mass;
    float inv_mass;
    float inertia;
    float inv_inertia;
    float linear_damping;
    float angular_damping;
    float gravity_scale;
    bool fixed_rotation;
    bool is_awake;
    bool is_player;
    bool is_enemy;
    EntityId entity;
} RigidBody2DComponent;

typedef struct Collider2DComponent {
    ColliderShape2D shape_type;
    uint32_t layer_index;
    bool is_trigger;
    float friction;
    float restitution;
    float density;
    Vec2 offset;
    float radius;
    Vec2 half_extents;
    Vec2 vertices[PHYSICS_2D_MAX_POLY_VERTS];
    Vec2 normals[PHYSICS_2D_MAX_POLY_VERTS];
    uint32_t vertex_count;
} Collider2DComponent;

ENGINE_NODISCARD EngineResult rigidbody_2d_init(
    RigidBody2DComponent *body,
    BodyType2D type,
    float mass);

void rigidbody_2d_apply_force(
    RigidBody2DComponent *body,
    Vec2 force);

void rigidbody_2d_apply_impulse(
    RigidBody2DComponent *body,
    Vec2 impulse,
    Vec2 contact_vector);

ENGINE_NODISCARD EngineResult collider_2d_create_circle(
    Collider2DComponent *comp,
    float radius,
    uint32_t layer,
    bool is_trigger);

ENGINE_NODISCARD EngineResult collider_2d_create_box(
    Collider2DComponent *comp,
    Vec2 half_extents,
    uint32_t layer,
    bool is_trigger);

ENGINE_NODISCARD EngineResult collider_2d_create_polygon(
    Collider2DComponent *comp,
    const Vec2 *vertices,
    uint32_t count,
    uint32_t layer,
    bool is_trigger);

ENGINE_NODISCARD EngineResult collider_2d_compute_aabb(
    const Collider2DComponent *comp,
    Vec2 pos,
    float rot,
    AABB3 *out_aabb);

#endif
