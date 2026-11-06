#ifndef GAME_FPS_PHYSICAL_CARRYING_H
#define GAME_FPS_PHYSICAL_CARRYING_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_physical_carrying_defs.h"
#include "math/aabb3.h"
#include "math/quat.h"
#include "math/vec3.h"

typedef struct FpsPhysicalObjectDesc {
    Vec3 position;
    Quat rotation;
    AABB3 local_bounds;
    float mass;
    float kinetic_damage_factor;
} FpsPhysicalObjectDesc;

typedef struct FpsPhysicalObject {
    uint32_t id;
    uint32_t generation;
    Vec3 position;
    Vec3 velocity;
    Quat rotation;
    AABB3 local_bounds;
    float mass;
    float kinetic_damage_factor;
    uint32_t carrier_actor_id;
    uint32_t state;
    float transition_timer;
    float transition_duration;
    bool collider_active;
    bool is_valid;
} FpsPhysicalObject;

typedef struct FpsPhysicalCarryingManager {
    FpsPhysicalObject objects[FPS_PHYSICAL_OBJECT_CAPACITY];
    uint32_t count;
    uint32_t next_id;
} FpsPhysicalCarryingManager;

typedef bool (*FpsOverlapCheckFn)(AABB3 world_aabb, void *user_context);

ENGINE_NODISCARD EngineResult fps_physical_carrying_init(
    FpsPhysicalCarryingManager *mgr);

ENGINE_NODISCARD EngineResult fps_physical_carrying_register(
    FpsPhysicalCarryingManager *mgr,
    const FpsPhysicalObjectDesc *desc,
    uint32_t *out_id);

ENGINE_NODISCARD EngineResult fps_physical_carrying_focus(
    FpsPhysicalCarryingManager *mgr,
    uint32_t id,
    uint32_t actor_id);

ENGINE_NODISCARD EngineResult fps_physical_carrying_unfocus(
    FpsPhysicalCarryingManager *mgr,
    uint32_t id,
    uint32_t actor_id);

ENGINE_NODISCARD EngineResult fps_physical_carrying_start_pickup(
    FpsPhysicalCarryingManager *mgr,
    uint32_t id,
    uint32_t actor_id,
    float pickup_time);

ENGINE_NODISCARD EngineResult fps_physical_carrying_update(
    FpsPhysicalCarryingManager *mgr,
    uint32_t actor_id,
    Vec3 socket_pos,
    Quat socket_rot,
    float delta_time);

ENGINE_NODISCARD EngineResult fps_physical_carrying_try_drop(
    FpsPhysicalCarryingManager *mgr,
    uint32_t actor_id,
    Vec3 drop_target,
    FpsOverlapCheckFn overlap_fn,
    void *user_context,
    bool *out_dropped);

ENGINE_NODISCARD EngineResult fps_physical_carrying_throw(
    FpsPhysicalCarryingManager *mgr,
    uint32_t actor_id,
    Vec3 throw_velocity,
    float *out_damage_potential);

ENGINE_NODISCARD EngineResult fps_physical_carrying_step_physics(
    FpsPhysicalCarryingManager *mgr,
    float delta_time,
    float gravity);

ENGINE_NODISCARD EngineResult fps_physical_carrying_check_impact(
    FpsPhysicalCarryingManager *mgr,
    uint32_t id,
    Vec3 target_pos,
    float target_radius,
    float *out_applied_damage);

#endif
