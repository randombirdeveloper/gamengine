#include "game/fps_build_wall.h"
#include <math.h>
#include "core/core_defs.h"
#include "math/scalar_ops.h"

EngineResult fps_build_wall_manager_init(FpsBuildWallManager *manager)
{
    if (manager == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    FpsBuildWall zero_wall = {0};
    for (uint32_t i = U32_ZERO; i < FPS_BUILD_WALL_CAPACITY; i += U32_ONE) {
        manager->walls[i] = zero_wall;
    }
    manager->active_count = U32_ZERO;
    manager->next_generation = U32_ONE;
    return ENGINE_RESULT_OK;
}

EngineResult fps_build_wall_spawn(
    FpsBuildWallManager *manager,
    Vec3 position,
    float yaw_degrees,
    uint32_t *out_index)
{
    if (manager == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    uint32_t slot = FPS_BUILD_WALL_CAPACITY;
    for (uint32_t i = U32_ZERO; i < FPS_BUILD_WALL_CAPACITY; i += U32_ONE) {
        if (!manager->walls[i].is_active) {
            slot = i;
            break;
        }
    }
    if (slot == FPS_BUILD_WALL_CAPACITY) {
        slot = U32_ZERO;
    } else {
        manager->active_count += U32_ONE;
    }
    Vec3 pos = position;
    pos.y += FPS_BUILD_WALL_SPAWN_OFFSET_Y;
    manager->walls[slot] = (FpsBuildWall){
        .position = pos,
        .yaw_degrees = yaw_degrees,
        .health = FPS_BUILD_WALL_MAX_HEALTH,
        .max_health = FPS_BUILD_WALL_MAX_HEALTH,
        .crack_stage = FPS_BUILD_WALL_STAGE_0,
        .generation = manager->next_generation++,
        .is_active = true
    };
    if (out_index != NULL) { *out_index = slot; }
    return ENGINE_RESULT_OK;
}

EngineResult fps_build_wall_apply_damage(
    FpsBuildWallManager *manager,
    uint32_t index,
    uint32_t damage,
    bool *out_destroyed)
{
    if (manager == NULL || index >= FPS_BUILD_WALL_CAPACITY) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsBuildWall *wall = &manager->walls[index];
    if (!wall->is_active) {
        if (out_destroyed != NULL) { *out_destroyed = false; }
        return ENGINE_RESULT_OK;
    }
    if (damage >= wall->health) {
        wall->health = U32_ZERO;
        wall->is_active = false;
        if (manager->active_count > U32_ZERO) {
            manager->active_count -= U32_ONE;
        }
        if (out_destroyed != NULL) { *out_destroyed = true; }
        return ENGINE_RESULT_OK;
    }
    wall->health -= damage;
    if (wall->health <= FPS_BUILD_WALL_STAGE_CRITICAL) {
        wall->crack_stage = FPS_BUILD_WALL_STAGE_2;
    } else if (wall->health <= FPS_BUILD_WALL_STAGE_DAMAGED) {
        wall->crack_stage = FPS_BUILD_WALL_STAGE_1;
    } else {
        wall->crack_stage = FPS_BUILD_WALL_STAGE_0;
    }
    if (out_destroyed != NULL) { *out_destroyed = false; }
    return ENGINE_RESULT_OK;
}

EngineResult fps_build_wall_damage_in_radius(
    FpsBuildWallManager *manager,
    Vec3 center,
    float radius,
    uint32_t damage,
    uint32_t *out_destroyed_count)
{
    if (manager == NULL || radius <= FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t destroyed = U32_ZERO;
    float hw = FPS_BUILD_WALL_WIDTH * FPS_BUILD_WALL_HALF;
    float hh = FPS_BUILD_WALL_HEIGHT * FPS_BUILD_WALL_HALF;
    float ht = FPS_BUILD_WALL_THICKNESS * FPS_BUILD_WALL_HALF;
    for (uint32_t i = U32_ZERO; i < FPS_BUILD_WALL_CAPACITY; i += U32_ONE) {
        const FpsBuildWall *wall = &manager->walls[i];
        if (!wall->is_active) { continue; }
        float rad = -math_deg_to_rad_f32(wall->yaw_degrees);
        float cos_y = cosf(rad);
        float sin_y = sinf(rad);
        Vec3 rel = vec3_sub(center, wall->position);
        Vec3 loc = vec3_create(
            rel.x * cos_y - rel.z * sin_y,
            rel.y,
            rel.x * sin_y + rel.z * cos_y);
        Vec3 cl = vec3_create(
            math_clamp_f32(loc.x, -hw, hw),
            math_clamp_f32(loc.y, -hh, hh),
            math_clamp_f32(loc.z, -ht, ht));
        float d = vec3_distance(loc, cl);
        if (d <= radius) {
            float ratio = math_clamp_f32(FLOAT_ONE - (d / radius), FLOAT_ZERO, FLOAT_ONE);
            uint32_t applied = (uint32_t)((float)damage * ratio);
            if (applied == U32_ZERO) { applied = U32_ONE; }
            bool was_destroyed = false;
            EngineResult res = fps_build_wall_apply_damage(manager, i, applied, &was_destroyed);
            if (res != ENGINE_RESULT_OK) { return res; }
            if (was_destroyed) { destroyed += U32_ONE; }
        }
    }
    if (out_destroyed_count != NULL) { *out_destroyed_count = destroyed; }
    return ENGINE_RESULT_OK;
}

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

uint32_t fps_build_wall_get_color(const FpsBuildWall *wall)
{
    if (wall == NULL) { return FPS_BUILD_WALL_COLOR_INTACT; }
    if (wall->crack_stage == FPS_BUILD_WALL_STAGE_2) {
        return FPS_BUILD_WALL_COLOR_CRITICAL;
    }
    if (wall->crack_stage == FPS_BUILD_WALL_STAGE_1) {
        return FPS_BUILD_WALL_COLOR_DAMAGED;
    }
    return FPS_BUILD_WALL_COLOR_INTACT;
}
