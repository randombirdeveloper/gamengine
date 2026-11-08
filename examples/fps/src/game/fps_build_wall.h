#ifndef GAME_FPS_BUILD_WALL_H
#define GAME_FPS_BUILD_WALL_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_build_wall_defs.h"
#include "math/ray3.h"
#include "math/vec3.h"

typedef struct FpsBuildWall {
    Vec3 position;
    float yaw_degrees;
    uint32_t health;
    uint32_t max_health;
    uint32_t crack_stage;
    uint32_t generation;
    bool is_active;
    float impact_seconds;
    float collapse_seconds;
    uint32_t impact_sequence;
} FpsBuildWall;

typedef struct FpsBuildWallManager {
    FpsBuildWall walls[FPS_BUILD_WALL_CAPACITY];
    uint32_t active_count;
    uint32_t next_generation;
    float placement_distance;
    float fragment_seconds;
    float fragment_speed;
    float crack_gap;
    float gravity;
    bool placement_aim_blocked;
} FpsBuildWallManager;

ENGINE_NODISCARD EngineResult fps_build_wall_manager_init(
    FpsBuildWallManager *manager);

ENGINE_NODISCARD EngineResult fps_build_wall_spawn(
    FpsBuildWallManager *manager,
    Vec3 position,
    float yaw_degrees,
    uint32_t *out_index);

ENGINE_NODISCARD EngineResult fps_build_wall_apply_damage(
    FpsBuildWallManager *manager,
    uint32_t index,
    uint32_t damage,
    bool *out_destroyed);

ENGINE_NODISCARD EngineResult fps_build_wall_damage_in_radius(
    FpsBuildWallManager *manager,
    Vec3 center,
    float radius,
    uint32_t damage,
    uint32_t *out_destroyed_count);

ENGINE_NODISCARD EngineResult fps_build_wall_raycast(
    const FpsBuildWallManager *manager,
    Ray3 ray,
    float max_distance,
    float *out_distance,
    uint32_t *out_index);

ENGINE_NODISCARD EngineResult fps_build_wall_resolve_collision(
    const FpsBuildWallManager *manager,
    Vec3 position,
    float radius,
    Vec3 *out_position);

ENGINE_NODISCARD uint32_t fps_build_wall_get_color(
    const FpsBuildWall *wall);

#endif
