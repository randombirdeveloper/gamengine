#include "gameplay/gameplay_api.h"
#include <math.h>
#include <string.h>
#include "core/core_defs.h"

ENGINE_NODISCARD EngineResult gameplay_entity_set_position(
    EcsWorld *world,
    ComponentTypeId transform_type_id,
    EntityId entity,
    Vec3 position)
{
    if (world == NULL || !ecs_world_is_alive(world, entity)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Transform3D *tf = (Transform3D *)ecs_world_get_mut(world, entity, transform_type_id);
    if (tf == NULL) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    tf->position = position;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult gameplay_entity_get_position(
    const EcsWorld *world,
    ComponentTypeId transform_type_id,
    EntityId entity,
    Vec3 *out_position)
{
    if (world == NULL || out_position == NULL || !ecs_world_is_alive(world, entity)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    const Transform3D *tf = (const Transform3D *)ecs_world_get(world, entity, transform_type_id);
    if (tf == NULL) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    *out_position = tf->position;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult gameplay_entity_translate(
    EcsWorld *world,
    ComponentTypeId transform_type_id,
    EntityId entity,
    Vec3 delta)
{
    if (world == NULL || !ecs_world_is_alive(world, entity)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Transform3D *tf = (Transform3D *)ecs_world_get_mut(world, entity, transform_type_id);
    if (tf == NULL) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    tf->position = vec3_add(tf->position, delta);
    return ENGINE_RESULT_OK;
}

float gameplay_distance(
    Vec3 a,
    Vec3 b)
{
    return vec3_distance(a, b);
}

ENGINE_NODISCARD EngineResult gameplay_raycast_simple(
    const EcsWorld *world,
    ComponentTypeId transform_type_id,
    Vec3 origin,
    Vec3 direction,
    float max_dist,
    GameplayRaycastResult *out_result)
{
    if (world == NULL || out_result == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(out_result, (int)GAMEPLAY_API_U32_ZERO, sizeof(GameplayRaycastResult));

    const EcsSparseSet *set = ecs_world_get_sparse_set(world, transform_type_id);
    if (set == NULL) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }

    size_t count = ecs_sparse_set_dense_count(set);
    const EntityId *dense_entities = ecs_sparse_set_dense_entities(set);
    if (dense_entities == NULL && count > GAMEPLAY_API_SIZE_ZERO) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }

    float closest_dist = (max_dist > GAMEPLAY_API_FLOAT_ZERO) ? max_dist : GAMEPLAY_API_MAX_RAYCAST_DISTANCE;
    bool found_hit = false;
    EntityId closest_entity = ENTITY_ID_INVALID;
    Vec3 closest_pt = origin;

    Vec3 dir_norm = vec3_normalize(direction);

    for (size_t i = GAMEPLAY_API_SIZE_ZERO; i < count; ++i) {
        EntityId ent = dense_entities[i];
        const Transform3D *tf = (const Transform3D *)ecs_sparse_set_get(set, ent);
        if (tf == NULL) continue;

        Vec3 to_target = vec3_sub(tf->position, origin);
        float projection = vec3_dot(to_target, dir_norm);
        if (projection < GAMEPLAY_API_FLOAT_ZERO || projection > closest_dist) {
            continue;
        }

        Vec3 proj_pt = vec3_add(origin, vec3_scale(dir_norm, projection));
        float dist_sq = vec3_distance_sq(proj_pt, tf->position);
        float radius_sq = GAMEPLAY_API_DEFAULT_COLLISION_RADIUS * GAMEPLAY_API_DEFAULT_COLLISION_RADIUS;

        if (dist_sq <= radius_sq && projection < closest_dist) {
            closest_dist = projection;
            closest_entity = ent;
            closest_pt = proj_pt;
            found_hit = true;
        }
    }

    if (found_hit) {
        out_result->has_hit = true;
        out_result->entity = closest_entity;
        out_result->hit_point = closest_pt;
        out_result->distance = closest_dist;
    }

    return ENGINE_RESULT_OK;
}
