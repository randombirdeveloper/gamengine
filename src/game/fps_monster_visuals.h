#ifndef GAME_FPS_MONSTER_VISUALS_H
#define GAME_FPS_MONSTER_VISUALS_H

#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_monster_visuals_defs.h"
#include "math/vec3.h"

typedef struct FpsMonsterVisualProfile {
    float eye_height;
    float body_radius;
    float body_height;
    float mesh_scale;
    float head_anchor_y;
    const char *mesh_key;
    const char *skel_key;
    const char *idle_clip;
    const char *walk_clip;
} FpsMonsterVisualProfile;

ENGINE_NODISCARD EngineResult fps_monster_visuals_get_profile(
    uint32_t kind,
    FpsMonsterVisualProfile *out_profile);

ENGINE_NODISCARD EngineResult fps_monster_visuals_get_head_anchor(
    uint32_t kind,
    Vec3 base_position,
    Vec3 *out_head_anchor);

#endif
