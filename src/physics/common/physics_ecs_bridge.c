#include "physics/common/physics_ecs_bridge.h"
#include <string.h>

static void find_2d_component_types(
    const EcsWorld *ecs,
    ComponentTypeId *out_rb_type,
    ComponentTypeId *out_col_type)
{
    *out_rb_type = ECS_INVALID_COMPONENT_TYPE_ID;
    *out_col_type = ECS_INVALID_COMPONENT_TYPE_ID;
    for (size_t t = PHYSICS_BRIDGE_SZ_ZERO; t < ecs->component_count; t += PHYSICS_BRIDGE_SZ_ONE) {
        if (!ecs->component_registered[t] || ecs->descriptors[t].name == NULL) {
            continue;
        }
        if (strcmp(ecs->descriptors[t].name, PHYSICS_BRIDGE_NAME_RB2D) == (int)PHYSICS_BRIDGE_U32_ZERO) {
            *out_rb_type = (ComponentTypeId)t;
        } else if (strcmp(ecs->descriptors[t].name, PHYSICS_BRIDGE_NAME_COL2D) == (int)PHYSICS_BRIDGE_U32_ZERO) {
            *out_col_type = (ComponentTypeId)t;
        }
    }
}

static int32_t find_world_body_for_entity(const World2D *world, EntityId id)
{
    for (uint32_t i = PHYSICS_BRIDGE_U32_ZERO; i < world->body_count; i += PHYSICS_BRIDGE_U32_ONE) {
        if (world->body_active[i] && entity_id_equal(world->bodies[i].entity, id)) {
            return (int32_t)i;
        }
    }
    return -(int32_t)PHYSICS_BRIDGE_U32_ONE;
}

static void sync_ecs_to_world_2d(World2D *world, const EcsWorld *ecs)
{
    for (uint32_t i = PHYSICS_BRIDGE_U32_ZERO; i < world->body_count; i += PHYSICS_BRIDGE_U32_ONE) {
        if (world->body_active[i] &&
            (!entity_id_is_valid(world->bodies[i].entity) || !ecs_world_is_alive(ecs, world->bodies[i].entity))) {
            engine_result_ignore(world_2d_remove_body(world, i));
        }
    }

    ComponentTypeId rb_t = ECS_INVALID_COMPONENT_TYPE_ID;
    ComponentTypeId col_t = ECS_INVALID_COMPONENT_TYPE_ID;
    find_2d_component_types(ecs, &rb_t, &col_t);
    if (rb_t == ECS_INVALID_COMPONENT_TYPE_ID && col_t == ECS_INVALID_COMPONENT_TYPE_ID) {
        return;
    }

    for (size_t e = PHYSICS_BRIDGE_SZ_ZERO; e < ecs->entity_pool.capacity; e += PHYSICS_BRIDGE_SZ_ONE) {
        if (ecs->entity_pool.alive_flags[e] != ECS_FLAG_ALIVE) {
            continue;
        }
        EntityId id = { .index = (uint32_t)e, .generation = ecs->entity_pool.generations[e] };
        const RigidBody2DComponent *ecs_rb = (rb_t != ECS_INVALID_COMPONENT_TYPE_ID)
            ? (const RigidBody2DComponent *)ecs_world_get(ecs, id, rb_t) : NULL;
        const Collider2DComponent *ecs_col = (col_t != ECS_INVALID_COMPONENT_TYPE_ID)
            ? (const Collider2DComponent *)ecs_world_get(ecs, id, col_t) : NULL;
        if (ecs_rb == NULL && ecs_col == NULL) {
            continue;
        }

        int32_t existing = find_world_body_for_entity(world, id);
        if (existing >= (int32_t)PHYSICS_BRIDGE_U32_ZERO) {
            if (ecs_rb != NULL) {
                RigidBody2DComponent *wb = &world->bodies[(uint32_t)existing];
                wb->type = ecs_rb->type;
                wb->gravity_scale = ecs_rb->gravity_scale;
                wb->mass = ecs_rb->mass;
                wb->inv_mass = (wb->type == BODY_TYPE_2D_DYNAMIC && wb->mass > PHYSICS_BRIDGE_F32_ZERO)
                    ? (PHYSICS_BRIDGE_F32_ONE / wb->mass) : PHYSICS_BRIDGE_F32_ZERO;
                wb->linear_velocity = ecs_rb->linear_velocity;
            }
            continue;
        }

        RigidBody2DComponent body = {0};
        BodyType2D btype = (ecs_rb != NULL) ? ecs_rb->type : BODY_TYPE_2D_STATIC;
        float bmass = (ecs_rb != NULL && ecs_rb->mass > PHYSICS_BRIDGE_F32_ZERO) ? ecs_rb->mass : PHYSICS_BRIDGE_F32_ONE;
        engine_result_ignore(rigidbody_2d_init(&body, btype, bmass));
        body.entity = id;
        body.fixed_rotation = true;
        if (ecs_rb != NULL) {
            body.gravity_scale = ecs_rb->gravity_scale;
            body.linear_velocity = ecs_rb->linear_velocity;
        }

        Collider2DComponent col = {0};
        if (ecs_col != NULL && ecs_col->half_extents.x > PHYSICS_BRIDGE_F32_ZERO && ecs_col->half_extents.y > PHYSICS_BRIDGE_F32_ZERO) {
            engine_result_ignore(collider_2d_create_box(&col, ecs_col->half_extents, ecs_col->layer_index, ecs_col->is_trigger));
        } else if (ecs_col != NULL && ecs_col->radius > PHYSICS_BRIDGE_F32_ZERO) {
            engine_result_ignore(collider_2d_create_circle(&col, ecs_col->radius, ecs_col->layer_index, ecs_col->is_trigger));
        } else {
            Vec2 def_ext = vec2_create(PHYSICS_BRIDGE_DEFAULT_HALF_EXTENT, PHYSICS_BRIDGE_DEFAULT_HALF_EXTENT);
            engine_result_ignore(collider_2d_create_box(&col, def_ext, PHYSICS_BRIDGE_U32_ZERO, false));
        }

        uint32_t out_idx = PHYSICS_BRIDGE_U32_ZERO;
        engine_result_ignore(world_2d_add_body(world, &body, &col, &out_idx));
    }
}

static void sync_world_2d_velocities_to_ecs(const World2D *world, EcsWorld *ecs)
{
    ComponentTypeId rb_t = ECS_INVALID_COMPONENT_TYPE_ID;
    ComponentTypeId col_t = ECS_INVALID_COMPONENT_TYPE_ID;
    find_2d_component_types(ecs, &rb_t, &col_t);
    if (rb_t == ECS_INVALID_COMPONENT_TYPE_ID) {
        return;
    }
    for (uint32_t i = PHYSICS_BRIDGE_U32_ZERO; i < world->body_count; i += PHYSICS_BRIDGE_U32_ONE) {
        if (!world->body_active[i]) {
            continue;
        }
        const RigidBody2DComponent *wb = &world->bodies[i];
        if (!entity_id_is_valid(wb->entity) || !ecs_world_is_alive(ecs, wb->entity)) {
            continue;
        }
        RigidBody2DComponent *ecs_rb = (RigidBody2DComponent *)ecs_world_get_mut(ecs, wb->entity, rb_t);
        if (ecs_rb != NULL) {
            ecs_rb->position = wb->position;
            ecs_rb->linear_velocity = wb->linear_velocity;
        }
    }
}

ENGINE_NODISCARD EngineResult physics_ecs_bridge_step_2d(
    World2D *world,
    EcsWorld *ecs,
    ComponentTypeId transform_type,
    float dt)
{
    if (world == NULL || ecs == NULL || dt < PHYSICS_BRIDGE_DELTA_MIN) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    sync_ecs_to_world_2d(world, ecs);
    EngineResult res = world_2d_sync_from_ecs(world, ecs, transform_type);
    if (engine_result_is_error(res)) {
        return res;
    }
    res = world_2d_step(world, dt);
    if (engine_result_is_error(res)) {
        return res;
    }
    res = world_2d_sync_to_ecs(world, ecs, transform_type);
    if (engine_result_is_ok(res)) {
        sync_world_2d_velocities_to_ecs(world, ecs);
    }
    return res;
}

ENGINE_NODISCARD EngineResult physics_ecs_bridge_step_3d(
    World3D *world,
    EcsWorld *ecs,
    ComponentTypeId transform_type,
    float dt)
{
    if (world == NULL || ecs == NULL || dt < PHYSICS_BRIDGE_DELTA_MIN) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult res = world_3d_sync_from_ecs(world, ecs, transform_type);
    if (engine_result_is_error(res)) {
        return res;
    }
    res = world_3d_step(world, dt);
    if (engine_result_is_error(res)) {
        return res;
    }
    return world_3d_sync_to_ecs(world, ecs, transform_type);
}
