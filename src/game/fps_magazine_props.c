#include "game/fps_magazine_props.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_surface_query.h"
#include "math/math_defs.h"
#include "math/ray3.h"

EngineResult fps_magazine_pool_init(FpsMagazinePool *pool)
{
    FpsMagazineTuning tuning = {
        FPS_MAGAZINE_LIFETIME_DEFAULT, FPS_MAGAZINE_GRAVITY, FPS_MAGAZINE_DRAG,
        FPS_MAGAZINE_BOUNCE, FPS_MAGAZINE_FLOOR_Y,
        FPS_MAGAZINE_RAY_ORIGIN_OFFSET_Y, FPS_MAGAZINE_RAY_MAX_DISTANCE
    };
    return fps_magazine_pool_init_with_tuning(pool, &tuning);
}

EngineResult fps_magazine_pool_init_with_tuning(
    FpsMagazinePool *pool, const FpsMagazineTuning *tuning)
{
    if (pool == NULL || tuning == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    FpsMagazinePool zero = {0};
    *pool = zero;
    pool->tuning = *tuning;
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
    mag->lifetime = pool->tuning.lifetime_seconds;
    mag->is_active = true;
    return ENGINE_RESULT_OK;
}

EngineResult fps_magazine_pool_update(
    FpsMagazinePool *pool,
    float delta_time,
    const FpsHospital *hospital)
{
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

        mag->velocity.y -= pool->tuning.gravity * delta_time;
        mag->velocity.x *= pool->tuning.drag;
        mag->velocity.z *= pool->tuning.drag;

        mag->position.x += mag->velocity.x * delta_time;
        mag->position.y += mag->velocity.y * delta_time;
        mag->position.z += mag->velocity.z * delta_time;

        float floor_y = pool->tuning.floor_y;
        if (hospital != NULL) {
            Vec3 ray_origin = vec3_create(
                mag->position.x, mag->position.y + pool->tuning.ray_origin_offset_y,
                mag->position.z);
            Vec3 ray_dir = vec3_create(MATH_ZERO_F32, MATH_NEGATIVE_ONE_F32, MATH_ZERO_F32);
            Ray3 ray = ray3_create(ray_origin, ray_dir);
            FpsSurfaceHit hit = {0};
            EngineResult query_status = fps_surface_query_ray(
                hospital, ray, pool->tuning.ray_max_distance, &hit);
            if (query_status == ENGINE_RESULT_OK && hit.hit) {
                floor_y = hit.position.y;
            }
        }

        if (mag->position.y <= floor_y) {
            mag->position.y = floor_y;
            mag->velocity.y = -mag->velocity.y * pool->tuning.bounce;
            if (fabsf(mag->velocity.y) < pool->tuning.bounce) {
                mag->velocity.y = MATH_ZERO_F32;
            }
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_magazine_pool_clear(FpsMagazinePool *pool)
{
    if (pool == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    FpsMagazineTuning tuning = pool->tuning;
    return fps_magazine_pool_init_with_tuning(pool, &tuning);
}
