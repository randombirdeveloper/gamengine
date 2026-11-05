#include "game/fps_hit_zone.h"
#include <math.h>
#include "core/core_defs.h"

EngineResult fps_hit_zone_classify(
    AABB3 bounds,
    Vec3 hit_point,
    float head_fraction,
    uint32_t *out_zone)
{
    if (out_zone == NULL || head_fraction <= FLOAT_ZERO || head_fraction >= FPS_HIT_ZONE_BODY_SCALE) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float height = bounds.max.y - bounds.min.y;
    if (height <= FLOAT_ZERO || !isfinite(height)) {
        *out_zone = FPS_HIT_ZONE_BODY;
        return ENGINE_RESULT_OK;
    }
    float threshold = bounds.max.y - height * head_fraction;
    if (hit_point.y >= threshold) {
        *out_zone = FPS_HIT_ZONE_HEAD;
    } else {
        *out_zone = FPS_HIT_ZONE_BODY;
    }
    return ENGINE_RESULT_OK;
}

float fps_hit_zone_multiplier(
    uint32_t zone,
    float headshot_scale)
{
    if (zone == FPS_HIT_ZONE_HEAD && headshot_scale > FLOAT_ZERO) {
        return headshot_scale;
    }
    return FPS_HIT_ZONE_BODY_SCALE;
}
