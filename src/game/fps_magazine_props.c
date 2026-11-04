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

        Vec3 step = vec3_scale(mag->velocity, delta_time);
        float dist = vec3_length(step);
        if (dist > MATH_EPSILON_F32 && hospital != NULL) {
            Vec3 dir = vec3_scale(step, FPS_F32_ONE / dist);
            Ray3 ray = ray3_create(mag->position, dir);
            FpsSurfaceHit hit = {0};
            EngineResult query_status = fps_surface_query_ray(hospital, ray, dist, &hit);
            if (query_status == ENGINE_RESULT_OK && hit.hit && hit.distance <= dist) {
                mag->position = hit.position;
                float vn = vec3_dot(mag->velocity, hit.normal);
                if (vn < FPS_F32_ZERO) {
                    mag->velocity = vec3_sub(mag->velocity, vec3_scale(hit.normal, (FPS_F32_ONE + pool->tuning.bounce) * vn));
                }
                if (hit.normal.y > FPS_F32_HALF && fabsf(mag->velocity.y) < pool->tuning.bounce) {
                    mag->velocity.y = FPS_F32_ZERO;
                }
            } else {
                mag->position = vec3_add(mag->position, step);
            }
        } else {
            mag->position = vec3_add(mag->position, step);
        }

        if (mag->position.y <= pool->tuning.floor_y) {
            mag->position.y = pool->tuning.floor_y;
            if (mag->velocity.y < FPS_F32_ZERO) {
                mag->velocity.y = -mag->velocity.y * pool->tuning.bounce;
                if (fabsf(mag->velocity.y) < pool->tuning.bounce) {
                    mag->velocity.y = FPS_F32_ZERO;
                }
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
