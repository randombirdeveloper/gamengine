#include "game/fps_magazine_props.h"
#include <math.h>
#include "core/core_defs.h"
#include "math/math_defs.h"

EngineResult fps_magazine_pool_init(FpsMagazinePool *pool)
{
    if (pool == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsMagazinePool zero = {0};
    *pool = zero;
    return ENGINE_RESULT_OK;
}

EngineResult fps_magazine_pool_spawn(
    FpsMagazinePool *pool,
    uint32_t weapon_type,
    Vec3 spawn_pos,
    Vec3 linear_vel)
{
    if (pool == NULL || weapon_type >= FPS_WEAPON_COUNT ||
        !isfinite(spawn_pos.x) || !isfinite(spawn_pos.y) || !isfinite(spawn_pos.z)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t slot = pool->next_index;
    pool->next_index = (pool->next_index + U32_ONE) % FPS_MAGAZINE_POOL_CAPACITY;
    if (pool->count < FPS_MAGAZINE_POOL_CAPACITY) {
        pool->count += U32_ONE;
    }

    FpsDroppedMagazine *mag = &pool->magazines[slot];
    mag->weapon_type = weapon_type;
    mag->position = spawn_pos;
    mag->velocity = linear_vel;
    mag->rotation = quat_identity();
    mag->lifetime = FPS_MAGAZINE_LIFETIME_DEFAULT;
    mag->is_active = true;
    return ENGINE_RESULT_OK;
}

EngineResult fps_magazine_pool_update(
    FpsMagazinePool *pool,
    float delta_time,
    const FpsHospital *hospital)
{
    (void)hospital;
    if (pool == NULL || !isfinite(delta_time) || delta_time < MATH_ZERO_F32) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = U32_ZERO; i < FPS_MAGAZINE_POOL_CAPACITY; i += U32_ONE) {
        FpsDroppedMagazine *mag = &pool->magazines[i];
        if (!mag->is_active) {
            continue;
        }
        mag->lifetime -= delta_time;
        if (mag->lifetime <= MATH_ZERO_F32) {
            mag->is_active = false;
            continue;
        }

        mag->velocity.y -= FPS_MAGAZINE_GRAVITY * delta_time;
        mag->velocity.x *= FPS_MAGAZINE_DRAG;
        mag->velocity.z *= FPS_MAGAZINE_DRAG;

        mag->position.x += mag->velocity.x * delta_time;
        mag->position.y += mag->velocity.y * delta_time;
        mag->position.z += mag->velocity.z * delta_time;

        if (mag->position.y <= FPS_MAGAZINE_FLOOR_Y) {
            mag->position.y = FPS_MAGAZINE_FLOOR_Y;
            mag->velocity.y = -mag->velocity.y * FPS_MAGAZINE_BOUNCE;
            if (fabsf(mag->velocity.y) < FPS_MAGAZINE_BOUNCE) {
                mag->velocity.y = MATH_ZERO_F32;
            }
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_magazine_pool_clear(FpsMagazinePool *pool)
{
    return fps_magazine_pool_init(pool);
}
