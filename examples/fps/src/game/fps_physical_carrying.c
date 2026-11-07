#include "game/fps_physical_carrying.h"
#include <string.h>
#include "math/math_defs.h"

static FpsPhysicalObject *fps_physical_find_by_id(
    FpsPhysicalCarryingManager *mgr,
    uint32_t id)
{
    if (!mgr || id == FPS_PHYSICAL_INVALID_ID) {
        return NULL;
    }
    for (uint32_t i = FPS_CARRY_ZERO_U; i < mgr->count; ++i) {
        if (mgr->objects[i].is_valid && mgr->objects[i].id == id) {
            return &mgr->objects[i];
        }
    }
    return NULL;
}

static FpsPhysicalObject *fps_physical_find_by_actor(
    FpsPhysicalCarryingManager *mgr,
    uint32_t actor_id)
{
    if (!mgr || actor_id == FPS_PHYSICAL_ACTOR_NONE) {
        return NULL;
    }
    for (uint32_t i = FPS_CARRY_ZERO_U; i < mgr->count; ++i) {
        if (mgr->objects[i].is_valid && mgr->objects[i].carrier_actor_id == actor_id) {
            return &mgr->objects[i];
        }
    }
    return NULL;
}

EngineResult fps_physical_carrying_init(
    FpsPhysicalCarryingManager *mgr)
{
    if (!mgr) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(mgr, (int)FPS_CARRY_ZERO_U, sizeof(*mgr));
    mgr->next_id = FPS_PHYSICAL_FIRST_ID;
    return ENGINE_RESULT_OK;
}

EngineResult fps_physical_carrying_register(
    FpsPhysicalCarryingManager *mgr,
    const FpsPhysicalObjectDesc *desc,
    uint32_t *out_id)
{
    if (!mgr || !desc || !out_id) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (mgr->count >= FPS_PHYSICAL_OBJECT_CAPACITY) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    FpsPhysicalObject *obj = &mgr->objects[mgr->count++];
    memset(obj, (int)FPS_CARRY_ZERO_U, sizeof(*obj));
    obj->id = mgr->next_id++;
    obj->generation = FPS_CARRY_ONE_U;
    obj->position = desc->position;
    obj->rotation = desc->rotation;
    obj->local_bounds = desc->local_bounds;
    obj->mass = desc->mass > MATH_ZERO_F32 ? desc->mass : FPS_CARRY_DEFAULT_MASS;
    obj->kinetic_damage_factor = desc->kinetic_damage_factor > MATH_ZERO_F32 ?
        desc->kinetic_damage_factor : FPS_CARRY_DEFAULT_KINETIC_FACTOR;
    obj->state = FPS_CARRY_STATE_WORLD;
    obj->collider_active = true;
    obj->is_valid = true;
    *out_id = obj->id;
    return ENGINE_RESULT_OK;
}

EngineResult fps_physical_carrying_focus(
    FpsPhysicalCarryingManager *mgr,
    uint32_t id,
    uint32_t actor_id)
{
    if (!mgr || actor_id == FPS_PHYSICAL_ACTOR_NONE) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsPhysicalObject *obj = fps_physical_find_by_id(mgr, id);
    if (!obj) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    if (obj->state == FPS_CARRY_STATE_CARRIED || obj->state == FPS_CARRY_STATE_PICKING_UP) {
        return ENGINE_RESULT_OK;
    }
    obj->state = FPS_CARRY_STATE_FOCUSED;
    return ENGINE_RESULT_OK;
}

EngineResult fps_physical_carrying_unfocus(
    FpsPhysicalCarryingManager *mgr,
    uint32_t id,
    uint32_t actor_id)
{
    if (!mgr || actor_id == FPS_PHYSICAL_ACTOR_NONE) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsPhysicalObject *obj = fps_physical_find_by_id(mgr, id);
    if (!obj) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    if (obj->state == FPS_CARRY_STATE_FOCUSED) {
        obj->state = FPS_CARRY_STATE_WORLD;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_physical_carrying_start_pickup(
    FpsPhysicalCarryingManager *mgr,
    uint32_t id,
    uint32_t actor_id,
    float pickup_time)
{
    if (!mgr || actor_id == FPS_PHYSICAL_ACTOR_NONE) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsPhysicalObject *existing = fps_physical_find_by_actor(mgr, actor_id);
    if (existing) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsPhysicalObject *obj = fps_physical_find_by_id(mgr, id);
    if (!obj) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    if (obj->carrier_actor_id != FPS_PHYSICAL_ACTOR_NONE) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    obj->carrier_actor_id = actor_id;
    if (pickup_time <= MATH_ZERO_F32) {
        obj->state = FPS_CARRY_STATE_CARRIED;
        obj->transition_duration = MATH_ZERO_F32;
    } else {
        obj->state = FPS_CARRY_STATE_PICKING_UP;
        obj->transition_duration = pickup_time;
    }
    obj->transition_timer = MATH_ZERO_F32;
    obj->collider_active = false;
    obj->velocity = vec3_zero();
    return ENGINE_RESULT_OK;
}

EngineResult fps_physical_carrying_update(
    FpsPhysicalCarryingManager *mgr,
    uint32_t actor_id,
    Vec3 socket_pos,
    Quat socket_rot,
    float delta_time)
{
    if (!mgr || actor_id == FPS_PHYSICAL_ACTOR_NONE) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsPhysicalObject *obj = fps_physical_find_by_actor(mgr, actor_id);
    if (!obj) {
        return ENGINE_RESULT_OK;
    }
    if (obj->state == FPS_CARRY_STATE_PICKING_UP) {
        obj->transition_timer += delta_time;
        float factor = obj->transition_duration > MATH_ZERO_F32 ?
            (obj->transition_timer / obj->transition_duration) : MATH_ONE_F32;
        if (factor >= MATH_ONE_F32) {
            obj->state = FPS_CARRY_STATE_CARRIED;
            obj->position = socket_pos;
            obj->rotation = socket_rot;
        } else {
            obj->position = vec3_lerp(obj->position, socket_pos, factor);
            obj->rotation = quat_slerp(obj->rotation, socket_rot, factor);
        }
    } else if (obj->state == FPS_CARRY_STATE_CARRIED) {
        obj->position = socket_pos;
        obj->rotation = socket_rot;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_physical_carrying_try_drop(
    FpsPhysicalCarryingManager *mgr,
    uint32_t actor_id,
    Vec3 drop_target,
    FpsOverlapCheckFn overlap_fn,
    void *user_context,
    bool *out_dropped)
{
    if (!mgr || actor_id == FPS_PHYSICAL_ACTOR_NONE || !out_dropped) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_dropped = false;
    FpsPhysicalObject *obj = fps_physical_find_by_actor(mgr, actor_id);
    if (!obj || (obj->state != FPS_CARRY_STATE_CARRIED && obj->state != FPS_CARRY_STATE_PICKING_UP)) {
        return ENGINE_RESULT_OK;
    }
    AABB3 target_aabb = aabb3_from_center_extents(drop_target, aabb3_half_extents(obj->local_bounds));
    if (overlap_fn && overlap_fn(target_aabb, user_context)) {
        return ENGINE_RESULT_OK;
    }
    obj->position = drop_target;
    obj->carrier_actor_id = FPS_PHYSICAL_ACTOR_NONE;
    obj->state = FPS_CARRY_STATE_WORLD;
    obj->collider_active = true;
    obj->velocity = vec3_zero();
    *out_dropped = true;
    return ENGINE_RESULT_OK;
}

EngineResult fps_physical_carrying_throw(
    FpsPhysicalCarryingManager *mgr,
    uint32_t actor_id,
    Vec3 throw_velocity,
    float *out_damage_potential)
{
    if (!mgr || actor_id == FPS_PHYSICAL_ACTOR_NONE) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsPhysicalObject *obj = fps_physical_find_by_actor(mgr, actor_id);
    if (!obj || (obj->state != FPS_CARRY_STATE_CARRIED && obj->state != FPS_CARRY_STATE_PICKING_UP)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    obj->carrier_actor_id = FPS_PHYSICAL_ACTOR_NONE;
    obj->state = FPS_CARRY_STATE_THROWING;
    obj->velocity = throw_velocity;
    obj->collider_active = true;
    if (out_damage_potential) {
        float speed = vec3_length(throw_velocity);
        *out_damage_potential = speed * obj->mass * obj->kinetic_damage_factor;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_physical_carrying_step_physics(
    FpsPhysicalCarryingManager *mgr,
    float delta_time,
    float gravity)
{
    if (!mgr) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = FPS_CARRY_ZERO_U; i < mgr->count; ++i) {
        FpsPhysicalObject *obj = &mgr->objects[i];
        if (!obj->is_valid || obj->carrier_actor_id != FPS_PHYSICAL_ACTOR_NONE) {
            continue;
        }
        if (obj->state == FPS_CARRY_STATE_THROWING || obj->state == FPS_CARRY_STATE_WORLD) {
            obj->velocity.y -= gravity * delta_time;
            obj->velocity = vec3_scale(obj->velocity, FPS_CARRY_AIR_DRAG);
            obj->position = vec3_add(obj->position, vec3_scale(obj->velocity, delta_time));
            if (obj->position.y <= FPS_CARRY_FLOOR_Y) {
                obj->position.y = FPS_CARRY_FLOOR_Y;
                obj->velocity.y = -obj->velocity.y * FPS_CARRY_BOUNCE_DAMPING;
                if (obj->velocity.y < FPS_CARRY_MIN_IMPACT_SPEED) {
                    obj->velocity.y = MATH_ZERO_F32;
                }
                obj->velocity.x *= FPS_CARRY_BOUNCE_DAMPING;
                obj->velocity.z *= FPS_CARRY_BOUNCE_DAMPING;
                if (vec3_length(obj->velocity) < FPS_CARRY_MIN_IMPACT_SPEED) {
                    obj->velocity = vec3_zero();
                    obj->state = FPS_CARRY_STATE_WORLD;
                }
            }
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_physical_carrying_check_impact(
    FpsPhysicalCarryingManager *mgr,
    uint32_t id,
    Vec3 target_pos,
    float target_radius,
    float *out_applied_damage)
{
    if (!mgr || !out_applied_damage) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_applied_damage = MATH_ZERO_F32;
    FpsPhysicalObject *obj = fps_physical_find_by_id(mgr, id);
    if (!obj || !obj->is_valid || obj->state != FPS_CARRY_STATE_THROWING) {
        return ENGINE_RESULT_OK;
    }
    float dist = vec3_distance(obj->position, target_pos);
    if (dist <= target_radius) {
        float speed = vec3_length(obj->velocity);
        if (speed >= FPS_CARRY_MIN_IMPACT_SPEED) {
            *out_applied_damage = speed * obj->mass * obj->kinetic_damage_factor;
            obj->velocity = vec3_scale(obj->velocity, -FPS_CARRY_BOUNCE_DAMPING);
            obj->state = FPS_CARRY_STATE_WORLD;
        }
    }
    return ENGINE_RESULT_OK;
}
