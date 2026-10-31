#include "physics/physics_2d/world_2d.h"
#include <string.h>
#include "math/transform2d_adapter.h"
#include "physics/physics_2d/solver_2d.h"

ENGINE_NODISCARD EngineResult world_2d_init(
    World2D *world,
    Allocator *allocator,
    const CollisionMatrix *matrix,
    Vec2 gravity)
{
    if (world == NULL || allocator == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    memset(world, (int)PHYSICS_2D_U32_ZERO, sizeof(World2D));
    world->allocator = allocator;
    world->collision_matrix = matrix;
    world->gravity = gravity;
    world->cell_size = PHYSICS_2D_DEFAULT_CELL_SIZE;
    world->velocity_iterations = PHYSICS_2D_DEFAULT_VELOCITY_ITERS;
    world->position_iterations = PHYSICS_2D_DEFAULT_POSITION_ITERS;
    return broadphase_grid_2d_init(&world->broadphase, world->cell_size);
}

ENGINE_NODISCARD EngineResult world_2d_cleanup(World2D *world)
{
    if (world == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    memset(world->body_active, (int)PHYSICS_2D_U32_ZERO, sizeof(world->body_active));
    world->body_count = PHYSICS_2D_U32_ZERO;
    world->contact_count = PHYSICS_2D_U32_ZERO;
    world->trigger_count = PHYSICS_2D_U32_ZERO;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult world_2d_add_body(
    World2D *world,
    const RigidBody2DComponent *body,
    const Collider2DComponent *collider,
    uint32_t *out_body_idx)
{
    if (world == NULL || body == NULL || collider == NULL || out_body_idx == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = PHYSICS_2D_U32_ZERO; i < PHYSICS_2D_MAX_BODIES; ++i) {
        if (!world->body_active[i]) {
            world->bodies[i] = *body;
            world->colliders[i] = *collider;
            world->body_active[i] = true;
            if (i >= world->body_count) world->body_count = i + PHYSICS_2D_U32_ONE;
            *out_body_idx = i;
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
}

ENGINE_NODISCARD EngineResult world_2d_remove_body(World2D *world, uint32_t body_idx)
{
    if (world == NULL || body_idx >= PHYSICS_2D_MAX_BODIES || !world->body_active[body_idx]) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    world->body_active[body_idx] = false;
    world->bodies[body_idx].type = BODY_TYPE_2D_STATIC;
    world->bodies[body_idx].inv_mass = PHYSICS_2D_FLOAT_ZERO;
    world->bodies[body_idx].inv_inertia = PHYSICS_2D_FLOAT_ZERO;
    world->bodies[body_idx].entity = ENTITY_ID_INVALID;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult world_2d_get_body(
    World2D *world, uint32_t body_idx, RigidBody2DComponent **out_body)
{
    if (world == NULL || body_idx >= PHYSICS_2D_MAX_BODIES || !world->body_active[body_idx] || out_body == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_body = &world->bodies[body_idx];
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult world_2d_get_collider(
    World2D *world, uint32_t body_idx, Collider2DComponent **out_collider)
{
    if (world == NULL || body_idx >= PHYSICS_2D_MAX_BODIES || !world->body_active[body_idx] || out_collider == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_collider = &world->colliders[body_idx];
    return ENGINE_RESULT_OK;
}

static void world_2d_integrate_forces(World2D *world, float dt)
{
    for (uint32_t i = PHYSICS_2D_U32_ZERO; i < world->body_count; ++i) {
        if (!world->body_active[i]) continue;
        RigidBody2DComponent *b = &world->bodies[i];
        if (b->type != BODY_TYPE_2D_DYNAMIC) continue;

        Vec2 grav = vec2_scale(world->gravity, b->gravity_scale);
        Vec2 accel = vec2_add(grav, vec2_scale(b->force, b->inv_mass));
        b->linear_velocity = vec2_add(b->linear_velocity, vec2_scale(accel, dt));
        b->angular_velocity += (b->torque * b->inv_inertia) * dt;
        b->force = vec2_zero();
        b->torque = PHYSICS_2D_FLOAT_ZERO;

        float ld = PHYSICS_2D_FLOAT_ONE / (PHYSICS_2D_FLOAT_ONE + (dt * b->linear_damping));
        b->linear_velocity = vec2_scale(b->linear_velocity, ld);
        b->angular_velocity /= (PHYSICS_2D_FLOAT_ONE + (dt * b->angular_damping));
    }
}

ENGINE_NODISCARD EngineResult world_2d_step(World2D *world, float dt)
{
    if (world == NULL || dt <= PHYSICS_2D_FLOAT_ZERO) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;

    world_2d_integrate_forces(world, dt);

    EngineResult res = broadphase_grid_2d_clear(&world->broadphase);
    if (res != ENGINE_RESULT_OK) return res;

    for (uint32_t i = PHYSICS_2D_U32_ZERO; i < world->body_count; ++i) {
        if (!world->body_active[i]) continue;
        AABB3 box;
        res = collider_2d_compute_aabb(&world->colliders[i], world->bodies[i].position, world->bodies[i].rotation, &box);
        if (res != ENGINE_RESULT_OK) return res;

        res = broadphase_grid_2d_insert(
            &world->broadphase, i, world->bodies[i].entity, box,
            world->colliders[i].layer_index, world->colliders[i].is_trigger,
            world->bodies[i].type == BODY_TYPE_2D_DYNAMIC);
        if (res != ENGINE_RESULT_OK) return res;
    }

    res = broadphase_grid_2d_find_pairs(&world->broadphase, world->collision_matrix);
    if (res != ENGINE_RESULT_OK) return res;

    const BroadphasePair2D *pairs = NULL;
    uint32_t pair_count = PHYSICS_2D_U32_ZERO;
    res = broadphase_grid_2d_get_pairs(&world->broadphase, &pairs, &pair_count);
    if (res != ENGINE_RESULT_OK) return res;

    world->contact_count = PHYSICS_2D_U32_ZERO;
    world->trigger_count = PHYSICS_2D_U32_ZERO;

    for (uint32_t i = PHYSICS_2D_U32_ZERO; i < pair_count; ++i) {
        uint32_t a = pairs[i].body_a, b = pairs[i].body_b;
        ContactManifold2D m;
        bool has_contact = false;
        res = narrowphase_2d_collide(
            &world->colliders[a], world->bodies[a].position, world->bodies[a].rotation,
            &world->colliders[b], world->bodies[b].position, world->bodies[b].rotation,
            &m, &has_contact);
        if (res != ENGINE_RESULT_OK || !has_contact) continue;

        if (world->colliders[a].is_trigger || world->colliders[b].is_trigger) {
            if (world->trigger_count < PHYSICS_2D_MAX_TRIGGERS) {
                world->triggers[world->trigger_count++] = (TriggerEvent2D){
                    .entity_a = world->bodies[a].entity,
                    .entity_b = world->bodies[b].entity,
                    .type = TRIGGER_EVENT_2D_ENTER
                };
            }
        } else if (world->contact_count < PHYSICS_2D_MAX_CONTACTS) {
            m.body_a = a;
            m.body_b = b;
            m.entity_a = world->bodies[a].entity;
            m.entity_b = world->bodies[b].entity;
            world->contacts[world->contact_count++] = m;
        }
    }

    res = solver_2d_solve_velocities(
        world->bodies, world->body_count, world->contacts,
        world->contact_count, dt, world->velocity_iterations);
    if (res != ENGINE_RESULT_OK) return res;

    for (uint32_t i = PHYSICS_2D_U32_ZERO; i < world->body_count; ++i) {
        if (!world->body_active[i]) continue;
        RigidBody2DComponent *b = &world->bodies[i];
        if (b->type != BODY_TYPE_2D_DYNAMIC) continue;
        b->position = vec2_add(b->position, vec2_scale(b->linear_velocity, dt));
        if (!b->fixed_rotation) b->rotation += b->angular_velocity * dt;
    }

    return solver_2d_solve_positions(
        world->bodies, world->body_count, world->contacts,
        world->contact_count, world->position_iterations);
}

ENGINE_NODISCARD EngineResult world_2d_raycast(
    const World2D *world, Ray3 ray, float max_dist,
    CollisionMask mask, PhysicsRayHit3D *out_hit)
{
    if (world == NULL || out_hit == NULL || max_dist <= PHYSICS_2D_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(out_hit, (int)PHYSICS_2D_U32_ZERO, sizeof(PhysicsRayHit3D));
    out_hit->entity = ENTITY_ID_INVALID;

    float closest = max_dist;
    PhysicsRayHit3D best;
    memset(&best, (int)PHYSICS_2D_U32_ZERO, sizeof(PhysicsRayHit3D));

    for (uint32_t i = PHYSICS_2D_U32_ZERO; i < world->body_count; ++i) {
        if (!world->body_active[i]) continue;
        const Collider2DComponent *c = &world->colliders[i];
        if (((PHYSICS_2D_U32_ONE << c->layer_index) & mask) == PHYSICS_2D_U32_ZERO) continue;

        PhysicsRayHit3D hit;
        EngineResult res = narrowphase_2d_raycast(c, world->bodies[i].position, world->bodies[i].rotation, ray, closest, &hit);
        if (res == ENGINE_RESULT_OK && hit.has_hit && hit.distance < closest) {
            closest = hit.distance;
            best = hit;
            best.entity = world->bodies[i].entity;
        }
    }
    if (best.has_hit) *out_hit = best;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult world_2d_sync_to_ecs(
    const World2D *world, EcsWorld *ecs, ComponentTypeId transform_type)
{
    if (world == NULL || ecs == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    for (uint32_t i = PHYSICS_2D_U32_ZERO; i < world->body_count; ++i) {
        if (!world->body_active[i]) continue;
        const RigidBody2DComponent *b = &world->bodies[i];
        if (!entity_id_is_valid(b->entity) || !ecs_world_is_alive(ecs, b->entity)) continue;
        Transform3D *tf = (Transform3D *)ecs_world_get_mut(ecs, b->entity, transform_type);
        if (tf != NULL) {
            Vec2 scale_xy = vec2_create(tf->scale.x, tf->scale.y);
            float scale_z = tf->scale.z;
            Pose2D pose = pose2d_create(b->position, b->rotation, scale_xy, tf->position.z);
            *tf = pose2d_to_transform3d(&pose);
            tf->scale.z = scale_z;
        }
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult world_2d_sync_from_ecs(
    World2D *world, const EcsWorld *ecs, ComponentTypeId transform_type)
{
    if (world == NULL || ecs == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    for (uint32_t i = PHYSICS_2D_U32_ZERO; i < world->body_count; ++i) {
        if (!world->body_active[i]) continue;
        RigidBody2DComponent *b = &world->bodies[i];
        if (!entity_id_is_valid(b->entity) || !ecs_world_is_alive(ecs, b->entity)) continue;
        const Transform3D *tf = (const Transform3D *)ecs_world_get(ecs, b->entity, transform_type);
        if (tf != NULL) {
            Pose2D pose = pose2d_from_transform3d(tf);
            b->position = pose.position;
            b->rotation = pose.rotation_rad;
        }
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult world_2d_get_triggers(
    const World2D *world, const TriggerEvent2D **out_triggers, uint32_t *out_count)
{
    if (world == NULL || out_triggers == NULL || out_count == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_triggers = world->triggers;
    *out_count = world->trigger_count;
    return ENGINE_RESULT_OK;
}
