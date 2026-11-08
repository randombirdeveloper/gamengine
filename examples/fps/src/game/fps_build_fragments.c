#include "game/fps_build_fragments.h"
#include <math.h>
#include "core/core_defs.h"
#include "math/scalar_ops.h"

EngineResult fps_build_fragments_step(FpsBuildWallManager *manager, float delta_time)
{
    if (manager == NULL || !isfinite(delta_time) || delta_time < FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t index = U32_ZERO; index < FPS_BUILD_WALL_CAPACITY; index += U32_ONE) {
        FpsBuildWall *wall = &manager->walls[index];
        wall->impact_seconds = fmaxf(FLOAT_ZERO, wall->impact_seconds - delta_time);
        wall->collapse_seconds = fmaxf(FLOAT_ZERO, wall->collapse_seconds - delta_time);
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_build_fragments_query(
    const FpsBuildWallManager *manager, uint32_t wall_index, uint32_t fragment_index, FpsBuildFragment *out_fragment)
{
    if (manager == NULL || out_fragment == NULL || wall_index >= FPS_BUILD_WALL_CAPACITY ||
        fragment_index >= FPS_BUILD_FRAGMENT_COUNT) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_fragment = (FpsBuildFragment)CORE_ZERO_INIT;
    const FpsBuildWall *wall = &manager->walls[wall_index];
    if (!wall->is_active && wall->collapse_seconds <= FLOAT_ZERO) { return ENGINE_RESULT_OK; }
    float column = (float)(fragment_index % FPS_BUILD_FRAGMENT_COLUMNS);
    float row = (float)(fragment_index / FPS_BUILD_FRAGMENT_COLUMNS);
    float width = FPS_BUILD_WALL_WIDTH / (float)FPS_BUILD_FRAGMENT_COLUMNS;
    float height = FPS_BUILD_WALL_HEIGHT / (float)FPS_BUILD_FRAGMENT_ROWS;
    Vec3 local = vec3_create((column + FPS_BUILD_WALL_HALF) * width - FPS_BUILD_WALL_WIDTH * FPS_BUILD_WALL_HALF,
        (row + FPS_BUILD_WALL_HALF) * height - FPS_BUILD_WALL_HEIGHT * FPS_BUILD_WALL_HALF, FLOAT_ZERO);
    float yaw = math_deg_to_rad_f32(wall->yaw_degrees);
    float gap = wall->health < wall->max_health ? manager->crack_gap : FLOAT_ZERO;
    float damage_ratio = wall->max_health > U32_ZERO ? FLOAT_ONE - (float)wall->health / (float)wall->max_health : FLOAT_ZERO;
    float elapsed = manager->fragment_seconds - wall->impact_seconds;
    bool flying = !wall->is_active || (damage_ratio > FLOAT_ZERO &&
        fragment_index % FPS_BUILD_FRAGMENT_COLUMNS < wall->crack_stage + U32_ONE);
    if (flying) {
        if (wall->impact_seconds <= FLOAT_ZERO) { return ENGINE_RESULT_OK; }
        local.x += local.x * manager->fragment_speed * elapsed;
        local.z += sinf((float)fragment_index + (float)wall->impact_sequence) * manager->fragment_speed * elapsed;
        local.y += manager->fragment_speed * elapsed - FPS_BUILD_WALL_HALF * manager->gravity * elapsed * elapsed;
    } else {
        local.z += sinf((float)fragment_index) * gap * damage_ratio;
    }
    out_fragment->position = vec3_add(wall->position, vec3_create(
        local.x * cosf(yaw) + local.z * sinf(yaw), local.y, -local.x * sinf(yaw) + local.z * cosf(yaw)));
    out_fragment->position.y = fmaxf(height * FPS_BUILD_WALL_HALF, out_fragment->position.y);
    float scale = flying ? fmaxf(FLOAT_ZERO, wall->impact_seconds / manager->fragment_seconds) : FLOAT_ONE;
    out_fragment->scale = vec3_scale(vec3_create(width - gap, height - gap, FPS_BUILD_WALL_THICKNESS), scale);
    out_fragment->rotation = quat_from_euler(flying ? elapsed : FLOAT_ZERO, yaw, flying ? elapsed : FLOAT_ZERO);
    out_fragment->color = fps_build_wall_get_color(wall);
    out_fragment->visible = true;
    return ENGINE_RESULT_OK;
}
