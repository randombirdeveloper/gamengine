#include "game/fps_viewmodel_ads.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_defs.h"
#include "math/scalar_ops.h"

EngineResult fps_viewmodel_ads_offset(
    uint32_t weapon_type,
    float aim_blend,
    bool is_overlay,
    Vec3 base_offset,
    Vec3 sight_socket,
    float scale,
    Vec3 *out_offset)
{
    if (out_offset == NULL || weapon_type >= FPS_WEAPON_COUNT || !isfinite(aim_blend) ||
        !isfinite(scale) || scale <= FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float blend = math_clamp_f32(aim_blend, FLOAT_ZERO, FPS_F32_ONE);
    if (blend <= FLOAT_ZERO) {
        *out_offset = base_offset;
        return ENGINE_RESULT_OK;
    }
    if (is_overlay && blend >= FPS_ADS_OVERLAY_HIDE_THRESHOLD) {
        float factor = (blend - FPS_ADS_OVERLAY_HIDE_THRESHOLD) / (FPS_F32_ONE - FPS_ADS_OVERLAY_HIDE_THRESHOLD);
        Vec3 lowered = base_offset;
        lowered.y += FPS_ADS_OVERLAY_LOWER_OFFSET_Y * factor;
        *out_offset = lowered;
        return ENGINE_RESULT_OK;
    }
    Vec3 target = vec3_create(FLOAT_ZERO, -sight_socket.y * scale, base_offset.z);
    *out_offset = vec3_lerp(base_offset, target, blend);
    return ENGINE_RESULT_OK;
}
