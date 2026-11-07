#include "physics/physics_3d/world_3d.h"
#include "math/quat.h"
#include <string.h>

ENGINE_NODISCARD EngineResult world_3d_init(
    World3D *world,
    Allocator *allocator,
    Vec3 gravity)
{
    if (world == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(world, (int)PHYSICS_3D_U32_ZERO, sizeof(World3D));
    world->allocator = allocator;
    world->gravity = gravity;
    world->velocity_iterations = PHYSICS_3D_DEFAULT_VELOCITY_ITERS;
    world->position_iterations = PHYSICS_3D_DEFAULT_POSITION_ITERS;
    return broadphase_bvh_3d_init(&world->bvh);
}

EngineResult world_3d_cleanup(
    World3D *world)
{
    if (world == NULL || world->allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    world->body_count = PHYSICS_3D_U32_ZERO;
    world->contact_count = PHYSICS_3D_U32_ZERO;
    engine_result_ignore(broadphase_bvh_3d_clear(&world->bvh));
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult world_3d_add_body(
    World3D *world,
    EntityId entity,
    const RigidBody3DComponent *body,
    const Collider3DComponent *collider,
    const Transform3D *transform,
    uint32_t *out_body_index)
{
    if (world == NULL || body == NULL || collider == NULL || transform == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (world->body_count >= PHYSICS_3D_MAX_BODIES) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    uint32_t idx = world->body_count;
    world->body_count += PHYSICS_3D_U32_ONE;

    world->entities[idx] = entity;
    world->bodies[idx] = *body;
    world->colliders[idx] = *collider;
    world->transforms[idx] = *transform;

    EngineResult res = collider_3d_update_bounds(&world->colliders[idx], &world->transforms[idx]);
    if (engine_result_is_error(res)) {
        world->body_count -= PHYSICS_3D_U32_ONE;
        return res;
    }

    if (out_body_index != NULL) {
        *out_body_index = idx;
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult world_3d_get_transform(
    const World3D *world,
    uint32_t body_index,
    Transform3D *out_transform)
{
    if (world == NULL || out_transform == NULL || body_index >= world->body_count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_transform = world->transforms[body_index];
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult world_3d_step(
    World3D *world,
    float fixed_dt)
{
    if (world == NULL || fixed_dt <= PHYSICS_3D_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    for (uint32_t i = PHYSICS_3D_U32_ZERO; i < world->body_count; i += PHYSICS_3D_U32_ONE) {
        RigidBody3DComponent *b = &world->bodies[i];
        if (b->type != BODY_TYPE_3D_DYNAMIC) {
            continue;
        }
        if (b->use_gravity) {
            b->linear_velocity = vec3_add(b->linear_velocity, vec3_scale(world->gravity, fixed_dt));
        }
        if (b->inv_mass > PHYSICS_3D_FLOAT_ZERO) {
            b->linear_velocity = vec3_add(b->linear_velocity, vec3_scale(b->force_accumulator, b->inv_mass * fixed_dt));
            b->angular_velocity = vec3_add(b->angular_velocity, vec3_scale(b->torque_accumulator, b->inv_mass * fixed_dt));
        }
        float damp = PHYSICS_3D_FLOAT_ONE - b->linear_damping * fixed_dt;
        if (damp < PHYSICS_3D_FLOAT_ZERO) damp = PHYSICS_3D_FLOAT_ZERO;
        b->linear_velocity = vec3_scale(b->linear_velocity, damp);
        float ang_damp = PHYSICS_3D_FLOAT_ONE - b->angular_damping * fixed_dt;
        if (ang_damp < PHYSICS_3D_FLOAT_ZERO) ang_damp = PHYSICS_3D_FLOAT_ZERO;
        b->angular_velocity = vec3_scale(b->angular_velocity, ang_damp);
        b->force_accumulator = vec3_create(PHYSICS_3D_FLOAT_ZERO, PHYSICS_3D_FLOAT_ZERO, PHYSICS_3D_FLOAT_ZERO);
        b->torque_accumulator = vec3_create(PHYSICS_3D_FLOAT_ZERO, PHYSICS_3D_FLOAT_ZERO, PHYSICS_3D_FLOAT_ZERO);
    }

    AABB3 leaf_bounds[PHYSICS_3D_MAX_BODIES] = {0};
    for (uint32_t i = PHYSICS_3D_U32_ZERO; i < world->body_count; i += PHYSICS_3D_U32_ONE) {
        engine_result_ignore(collider_3d_update_bounds(&world->colliders[i], &world->transforms[i]));
        leaf_bounds[i] = world->colliders[i].cached_world_bounds;
    }
    uint32_t expected_nodes = (world->body_count > PHYSICS_3D_U32_ZERO)
        ? (world->body_count * PHYSICS_3D_U32_TWO - PHYSICS_3D_U32_ONE)
        : PHYSICS_3D_U32_ZERO;
    if (world->bvh.node_count == expected_nodes && expected_nodes > PHYSICS_3D_U32_ZERO) {
        engine_result_ignore(broadphase_bvh_3d_refit(&world->bvh, leaf_bounds, world->body_count));
    } else {
        engine_result_ignore(broadphase_bvh_3d_clear(&world->bvh));
        for (uint32_t i = PHYSICS_3D_U32_ZERO; i < world->body_count; i += PHYSICS_3D_U32_ONE) {
            engine_result_ignore(broadphase_bvh_3d_insert(&world->bvh, i, leaf_bounds[i]));
        }
    }

    CollisionPair3D pairs[PHYSICS_3D_MAX_PAIRS];
    uint32_t pair_count = PHYSICS_3D_U32_ZERO;
    EngineResult res = broadphase_bvh_3d_generate_pairs(&world->bvh, pairs, PHYSICS_3D_MAX_PAIRS, &pair_count);
    if (engine_result_is_error(res)) {
        return res;
    }

    world->contact_count = PHYSICS_3D_U32_ZERO;
    for (uint32_t p = PHYSICS_3D_U32_ZERO; p < pair_count; p += PHYSICS_3D_U32_ONE) {
        uint32_t ca = pairs[p].collider_a;
        uint32_t cb = pairs[p].collider_b;
        if (world->bodies[ca].type == BODY_TYPE_3D_STATIC && world->bodies[cb].type == BODY_TYPE_3D_STATIC) {
            continue;
        }
        ContactManifold3D m = {0};
        res = narrowphase_3d_collide(&world->colliders[ca], &world->transforms[ca],
                                     &world->colliders[cb], &world->transforms[cb], &m);
        if (engine_result_is_ok(res) && m.penetration > PHYSICS_3D_FLOAT_ZERO) {
            if (world->contact_count < PHYSICS_3D_MAX_CONTACTS) {
                m.body_a = ca;
                m.body_b = cb;
                m.entity_a = world->entities[ca];
                m.entity_b = world->entities[cb];
                world->contacts[world->contact_count] = m;
                world->contact_count += PHYSICS_3D_U32_ONE;
            }
        }
    }

    engine_result_ignore(solver_3d_resolve_velocities(world->contacts, world->contact_count,
                                                      world->bodies, world->velocity_iterations));

    for (uint32_t i = PHYSICS_3D_U32_ZERO; i < world->body_count; i += PHYSICS_3D_U32_ONE) {
        RigidBody3DComponent *b = &world->bodies[i];
        if (b->type != BODY_TYPE_3D_DYNAMIC) {
            continue;
        }
        world->transforms[i].position = vec3_add(world->transforms[i].position,
                                                 vec3_scale(b->linear_velocity, fixed_dt));
        float ang_speed = vec3_length(b->angular_velocity);
        if (ang_speed > PHYSICS_3D_EPSILON) {
            Vec3 axis = vec3_scale(b->angular_velocity, PHYSICS_3D_FLOAT_ONE / ang_speed);
            Quat dq = quat_from_axis_angle(axis, ang_speed * fixed_dt);
            world->transforms[i].rotation = quat_normalize(quat_mul(dq, world->transforms[i].rotation));
        }
    }

    engine_result_ignore(solver_3d_resolve_positions(world->contacts, world->contact_count,
                                                    world->bodies, world->transforms, world->position_iterations));
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult world_3d_raycast(
    const World3D *world,
    Ray3 ray,
    float max_dist,
    uint32_t mask,
    PhysicsRayHit3D *out_hit)
{
    if (world == NULL || out_hit == NULL || max_dist <= PHYSICS_3D_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(out_hit, (int)PHYSICS_3D_U32_ZERO, sizeof(PhysicsRayHit3D));
    out_hit->distance = max_dist;

    uint32_t candidates[PHYSICS_3D_MAX_BODIES];
    uint32_t candidate_count = PHYSICS_3D_U32_ZERO;
    EngineResult res = broadphase_bvh_3d_query_ray(&world->bvh, ray, candidates, PHYSICS_3D_MAX_BODIES, &candidate_count);
    if (engine_result_is_error(res)) {
        return res;
    }

    for (uint32_t c = PHYSICS_3D_U32_ZERO; c < candidate_count; c += PHYSICS_3D_U32_ONE) {
        uint32_t idx = candidates[c];
        const Collider3DComponent *col = &world->colliders[idx];
        if ((col->layer_mask & mask) == PHYSICS_3D_U32_ZERO) {
            continue;
        }

        PhysicsRayHit3D hit = {0};
        Vec3 center = transform3d_transform_point(&world->transforms[idx], col->center_offset);

        if (col->shape == COLLIDER_SHAPE_3D_SPHERE) {
            res = narrowphase_3d_raycast_sphere(ray, center, col->radius, out_hit->distance, &hit);
        } else {
            Vec3 ext = col->shape == COLLIDER_SHAPE_3D_BOX ? col->half_extents : vec3_create(col->radius, col->height * PHYSICS_3D_FLOAT_HALF + col->radius, col->radius);
            res = narrowphase_3d_raycast_box(ray, center, ext, out_hit->distance, &hit);
        }

        if (engine_result_is_ok(res) && hit.has_hit && hit.distance < out_hit->distance) {
            *out_hit = hit;
            out_hit->entity = world->entities[idx];
        }
    }
    return ENGINE_RESULT_OK;
}

uint32_t world_3d_get_contact_count(
    const World3D *world)
{
    return world != NULL ? world->contact_count : PHYSICS_3D_U32_ZERO;
}

ENGINE_NODISCARD EngineResult world_3d_sync_to_ecs(
    const World3D *world,
    EcsWorld *ecs,
    ComponentTypeId transform_type)
{
    if (world == NULL || ecs == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = PHYSICS_3D_U32_ZERO; i < world->body_count; i += PHYSICS_3D_U32_ONE) {
        EntityId ent = world->entities[i];
        if (!entity_id_is_valid(ent) || !ecs_world_is_alive(ecs, ent)) {
            continue;
        }
        Transform3D *tf = (Transform3D *)ecs_world_get_mut(ecs, ent, transform_type);
        if (tf != NULL) {
            *tf = world->transforms[i];
        }
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult world_3d_sync_from_ecs(
    World3D *world,
    const EcsWorld *ecs,
    ComponentTypeId transform_type)
{
    if (world == NULL || ecs == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = PHYSICS_3D_U32_ZERO; i < world->body_count; i += PHYSICS_3D_U32_ONE) {
        EntityId ent = world->entities[i];
        if (!entity_id_is_valid(ent) || !ecs_world_is_alive(ecs, ent)) {
            continue;
        }
        const Transform3D *tf = (const Transform3D *)ecs_world_get(ecs, ent, transform_type);
        if (tf != NULL) {
            world->transforms[i] = *tf;
        }
    }
    return ENGINE_RESULT_OK;
}
