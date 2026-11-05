#include "game/fps_aim_optics.h"
#include <math.h>
#include "core/core_defs.h"

static float smoothstep_unit(float x)
{
    if (x <= FPS_AIM_BLEND_MIN) {
        return FPS_AIM_BLEND_MIN;
    }
    if (x >= FPS_AIM_BLEND_MAX) {
        return FPS_AIM_BLEND_MAX;
    }
    return x * x * (FPS_AIM_OPTICS_THREE - FPS_AIM_OPTICS_TWO * x);
}

float fps_aim_optics_magnification(
    const FpsAimState *state,
    const FpsAimWeaponScope *scope)
{
    if (state == NULL || scope == NULL || !scope->enabled || scope->stage_count == FPS_AIM_U32_ZERO) {
        return FPS_AIM_OPTICS_MIN_MAG;
    }
    uint32_t stage = state->zoom_stage < scope->stage_count ? state->zoom_stage : FPS_AIM_U32_ZERO;
    float target_mag = scope->stages[stage];
    if (target_mag < FPS_AIM_OPTICS_MIN_MAG) {
        target_mag = FPS_AIM_OPTICS_MIN_MAG;
    }
    float eased_blend = smoothstep_unit(state->blend);
    return FPS_AIM_OPTICS_MIN_MAG + (target_mag - FPS_AIM_OPTICS_MIN_MAG) * eased_blend;
}

float fps_aim_optics_clamp_fov(
    float fov_degrees,
    float min_fov_degrees,
    float max_fov_degrees)
{
    if (fov_degrees < min_fov_degrees) {
        return min_fov_degrees;
    }
    if (fov_degrees > max_fov_degrees) {
        return max_fov_degrees;
    }
    return fov_degrees;
}

float fps_aim_optics_effective_fov(
    float base_fov_degrees,
    float magnification)
{
    if (!isfinite(base_fov_degrees) || base_fov_degrees <= FLOAT_ZERO ||
        !isfinite(magnification) || magnification < FPS_AIM_OPTICS_MIN_MAG) {
        return base_fov_degrees;
    }
    float half_rad = base_fov_degrees * FPS_AIM_OPTICS_DEG_TO_RAD * FPS_AIM_OPTICS_HALF;
    float effective_half_rad = atanf(tanf(half_rad) / magnification);
    float eff_deg = effective_half_rad * FPS_AIM_OPTICS_RAD_TO_DEG * FPS_AIM_OPTICS_TWO;
    return fps_aim_optics_clamp_fov(eff_deg, FPS_AIM_OPTICS_MIN_FOV_DEG, base_fov_degrees);
}

float fps_aim_optics_look_scale(
    float magnification,
    float scope_sensitivity)
{
    if (!isfinite(magnification) || magnification < FPS_AIM_OPTICS_MIN_MAG) {
        magnification = FPS_AIM_OPTICS_MIN_MAG;
    }
    if (!isfinite(scope_sensitivity) || scope_sensitivity <= FLOAT_ZERO) {
        scope_sensitivity = FPS_AIM_DEFAULT_SENSITIVITY_SCALE;
    }
    return scope_sensitivity / magnification;
}
