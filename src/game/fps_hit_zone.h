#ifndef GAME_FPS_HIT_ZONE_H
#define GAME_FPS_HIT_ZONE_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_hit_zone_defs.h"
#include "math/aabb3.h"
#include "math/vec3.h"

ENGINE_NODISCARD EngineResult fps_hit_zone_classify(
    AABB3 bounds,
    Vec3 hit_point,
    float head_fraction,
    uint32_t *out_zone);

ENGINE_NODISCARD float fps_hit_zone_multiplier(
    uint32_t zone,
    float headshot_scale);

#endif
