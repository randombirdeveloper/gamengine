#include "game/fps_gurney_profile.h"
#include <math.h>
#include "core/core_defs.h"

EngineResult fps_gurney_profile_default(
    FpsGurneyProfile *out_profile, float gurney_yaw_deg)
{
    if (out_profile == NULL || !isfinite(gurney_yaw_deg)) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    *out_profile = (FpsGurneyProfile){
        .entry_offset = vec3_create(FPS_GURNEY_ENTRY_OFFSET_X, FPS_F32_ZERO, FPS_F32_ZERO),
        .lying_offset = vec3_create(FPS_F32_ZERO, FPS_GURNEY_LYING_EYE_Y, FPS_F32_ZERO),
        .exit_offsets = {
            vec3_create(FPS_GURNEY_EXIT_LEFT_X, FPS_F32_ZERO, FPS_F32_ZERO),
            vec3_create(FPS_GURNEY_EXIT_RIGHT_X, FPS_F32_ZERO, FPS_F32_ZERO)
        },
        .look_yaw_deg = gurney_yaw_deg,
        .max_yaw_delta_deg = FPS_GURNEY_MAX_YAW_DELTA_DEG,
        .min_pitch_deg = FPS_GURNEY_MIN_PITCH_DEG,
        .max_pitch_deg = FPS_GURNEY_MAX_PITCH_DEG_CLAMP,
        .approach_duration = FPS_GURNEY_APPROACH_SEC,
        .lowering_duration = FPS_GURNEY_LOWERING_SEC,
        .rising_duration = FPS_GURNEY_RISING_SEC,
        .max_reach_distance = FPS_GURNEY_MAX_REACH_M,
        .exit_probe_radius = FPS_GURNEY_EXIT_RADIUS_M
    };
    return ENGINE_RESULT_OK;
}

EngineResult fps_gurney_interaction_init(FpsGurneyInteraction *state)
{
    FpsGurneyTuning tuning = {
        FPS_GURNEY_APPROACH_SEC, FPS_GURNEY_LOWERING_SEC,
        FPS_GURNEY_RISING_SEC
    };
    return fps_gurney_interaction_init_with_tuning(state, &tuning);
}

EngineResult fps_gurney_interaction_init_with_tuning(
    FpsGurneyInteraction *state, const FpsGurneyTuning *tuning)
{
    if (state == NULL || tuning == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    *state = (FpsGurneyInteraction){
        .tuning = *tuning,
        .phase = FPS_GURNEY_PHASE_STANDING,
        .gurney_index = UINT32_MAX,
        .camera_orientation = quat_identity(),
        .transition_start_quat = quat_identity(),
        .transition_target_quat = quat_identity()
    };
    EngineResult result = fps_gurney_profile_default(
        &state->profile, FPS_F32_ZERO);
    if (engine_result_is_ok(result)) {
        if (tuning->approach_seconds > FPS_F32_ZERO) { state->profile.approach_duration = tuning->approach_seconds; }
        if (tuning->lowering_seconds > FPS_F32_ZERO) { state->profile.lowering_duration = tuning->lowering_seconds; }
        if (tuning->rising_seconds > FPS_F32_ZERO) { state->profile.rising_duration = tuning->rising_seconds; }
    }
    return result;
}
