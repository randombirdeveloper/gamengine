#include "physics/common/raycast_hit.h"
#include <string.h>

ENGINE_NODISCARD EngineResult physics_ray_hit_init(
    PhysicsRayHit3D *hit)
{
    if (hit == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(hit, (int)PHYSICS_U32_ZERO, sizeof(PhysicsRayHit3D));
    hit->entity = ENTITY_ID_INVALID;
    hit->has_hit = false;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult physics_ray_hit_create(
    EntityId entity,
    Vec3 point,
    Vec3 normal,
    float distance,
    float fraction,
    uint32_t layer_index,
    bool is_trigger,
    PhysicsRayHit3D *out_hit)
{
    if (out_hit == NULL || !entity_id_is_valid(entity) || distance < PHYSICS_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    out_hit->entity = entity;
    out_hit->point = point;
    out_hit->normal = normal;
    out_hit->distance = distance;
    out_hit->fraction = fraction;
    out_hit->layer_index = layer_index;
    out_hit->is_trigger = is_trigger;
    out_hit->has_hit = true;
    return ENGINE_RESULT_OK;
}

bool physics_ray_hit_is_valid(
    const PhysicsRayHit3D *hit)
{
    return (hit != NULL && hit->has_hit && entity_id_is_valid(hit->entity) &&
            hit->distance >= PHYSICS_FLOAT_ZERO);
}

ENGINE_NODISCARD EngineResult physics_ray_hit_sort_by_distance(
    PhysicsRayHit3D *hits,
    uint32_t count)
{
    if (count <= PHYSICS_U32_ONE) {
        return ENGINE_RESULT_OK;
    }
    if (hits == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = PHYSICS_U32_ONE; i < count; ++i) {
        PhysicsRayHit3D key = hits[i];
        uint32_t j = i;
        while (j > PHYSICS_U32_ZERO && hits[j - PHYSICS_U32_ONE].distance > key.distance) {
            hits[j] = hits[j - PHYSICS_U32_ONE];
            j -= PHYSICS_U32_ONE;
        }
        hits[j] = key;
    }
    return ENGINE_RESULT_OK;
}
