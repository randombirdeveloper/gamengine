#include "game/fps_build_wall_spatial.h"
#include <math.h>
#include "core/core_defs.h"
#include "math/scalar_ops.h"

static bool test_slab(
    float origin, float dir, float min_val, float max_val,
    float *t_min, float *t_max)
{
    if (fabsf(dir) <= FLOAT_ZERO) {
        return origin >= min_val && origin <= max_val;
    }
    float inv_d = FLOAT_ONE / dir;
    float t0 = (min_val - origin) * inv_d;
    float t1 = (max_val - origin) * inv_d;
    if (t0 > t1) { float temp = t0; t0 = t1; t1 = temp; }
    *t_min = t0 > *t_min ? t0 : *t_min;
    *t_max = t1 < *t_max ? t1 : *t_max;
    return *t_min <= *t_max;
}

EngineResult fps_build_wall_raycast(
    const FpsBuildWallManager *manager,
    Ray3 ray,
    float max_distance,
    float *out_distance,
    uint32_t *out_index)
{
    if (manager == NULL || out_distance == NULL || max_distance <= FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float best_dist = max_distance;
    uint32_t best_idx = FPS_BUILD_WALL_CAPACITY;
    float hw = FPS_BUILD_WALL_WIDTH * FPS_BUILD_WALL_HALF;
    float hh = FPS_BUILD_WALL_HEIGHT * FPS_BUILD_WALL_HALF;
    float ht = FPS_BUILD_WALL_THICKNESS * FPS_BUILD_WALL_HALF;
    for (uint32_t i = U32_ZERO; i < FPS_BUILD_WALL_CAPACITY; i += U32_ONE) {
        const FpsBuildWall *wall = &manager->walls[i];
        if (!wall->is_active) { continue; }
        float rad = -math_deg_to_rad_f32(wall->yaw_degrees);
        float cos_y = cosf(rad);
        float sin_y = sinf(rad);
        Vec3 rel_orig = vec3_sub(ray.origin, wall->position);
        Vec3 loc_orig = vec3_create(
            rel_orig.x * cos_y - rel_orig.z * sin_y,
            rel_orig.y,
            rel_orig.x * sin_y + rel_orig.z * cos_y
        );
        Vec3 loc_dir = vec3_create(
            ray.direction.x * cos_y - ray.direction.z * sin_y,
            ray.direction.y,
            ray.direction.x * sin_y + ray.direction.z * cos_y
        );
        float t0 = FLOAT_ZERO;
        float t1 = best_dist;
        if (test_slab(loc_orig.x, loc_dir.x, -hw, hw, &t0, &t1) &&
            test_slab(loc_orig.y, loc_dir.y, -hh, hh, &t0, &t1) &&
            test_slab(loc_orig.z, loc_dir.z, -ht, ht, &t0, &t1) &&
            t0 < best_dist) {
            best_dist = t0;
            best_idx = i;
        }
    }
    if (best_idx < FPS_BUILD_WALL_CAPACITY) {
        *out_distance = best_dist;
        if (out_index != NULL) { *out_index = best_idx; }
        return ENGINE_RESULT_OK;
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

EngineResult fps_build_wall_resolve_collision(
    const FpsBuildWallManager *manager,
    Vec3 position,
    float radius,
    Vec3 *out_position)
{
    if (manager == NULL || out_position == NULL || radius <= FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Vec3 pos = position;
    float hw = (FPS_BUILD_WALL_WIDTH * FPS_BUILD_WALL_HALF) + radius;
    float hh = (FPS_BUILD_WALL_HEIGHT * FPS_BUILD_WALL_HALF) + radius;
    float ht = (FPS_BUILD_WALL_THICKNESS * FPS_BUILD_WALL_HALF) + radius;
    for (uint32_t i = U32_ZERO; i < FPS_BUILD_WALL_CAPACITY; i += U32_ONE) {
        const FpsBuildWall *wall = &manager->walls[i];
        if (!wall->is_active) { continue; }
        float rad = -math_deg_to_rad_f32(wall->yaw_degrees);
        float cos_y = cosf(rad);
        float sin_y = sinf(rad);
        Vec3 rel = vec3_sub(pos, wall->position);
        Vec3 loc = vec3_create(
            rel.x * cos_y - rel.z * sin_y,
            rel.y,
            rel.x * sin_y + rel.z * cos_y
        );
        if (fabsf(loc.x) < hw && fabsf(loc.y) < hh && fabsf(loc.z) < ht) {
            float pen_x = hw - fabsf(loc.x);
            float pen_z = ht - fabsf(loc.z);
            if (pen_z < pen_x) {
                loc.z = loc.z >= FLOAT_ZERO ? ht + FPS_BUILD_WALL_COLLISION_EPSILON : -ht - FPS_BUILD_WALL_COLLISION_EPSILON;
            } else {
                loc.x = loc.x >= FLOAT_ZERO ? hw + FPS_BUILD_WALL_COLLISION_EPSILON : -hw - FPS_BUILD_WALL_COLLISION_EPSILON;
            }
            float inv_rad = math_deg_to_rad_f32(wall->yaw_degrees);
            float icos_y = cosf(inv_rad);
            float isin_y = sinf(inv_rad);
            pos = vec3_create(
                wall->position.x + (loc.x * icos_y - loc.z * isin_y),
                wall->position.y + loc.y,
                wall->position.z + (loc.x * isin_y + loc.z * icos_y)
            );
        }
    }
    *out_position = pos;
    return ENGINE_RESULT_OK;
}
