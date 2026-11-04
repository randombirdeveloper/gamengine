#ifndef GAME_FPS_MONSTER_NAVIGATION_H
#define GAME_FPS_MONSTER_NAVIGATION_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_hospital.h"
#include "game/fps_monster_navigation_defs.h"
#include "math/vec3.h"

typedef struct FpsMonsterNavPath {
    FpsNavigationSettings settings;
    float agent_radius;
    bool query_permitted;
    bool query_used;
    Vec3 waypoints[FPS_MONSTER_NAV_MAX_WAYPOINTS];
    uint32_t waypoint_count;
    uint32_t current_waypoint;
    Vec3 last_target;
    uint32_t last_nav_revision;
    float stuck_timer;
    Vec3 last_position;
    bool has_path;
    bool has_query;
} FpsMonsterNavPath;

ENGINE_NODISCARD EngineResult fps_monster_nav_init(
    FpsMonsterNavPath *nav);

ENGINE_NODISCARD EngineResult fps_monster_nav_update_path(
    FpsMonsterNavPath *nav,
    const FpsHospital *hospital,
    Vec3 monster_pos,
    Vec3 target_pos,
    uint32_t current_nav_revision);

ENGINE_NODISCARD EngineResult fps_monster_nav_get_direction(
    FpsMonsterNavPath *nav,
    Vec3 current_pos,
    float delta_time,
    Vec3 *out_move_dir,
    bool *out_has_arrived);

ENGINE_NODISCARD EngineResult fps_monster_nav_invalidate(
    FpsMonsterNavPath *nav);

#endif
