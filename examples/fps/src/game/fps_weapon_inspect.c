#include "game/fps_weapon_inspect.h"
#include <string.h>
#include "math/math_defs.h"

static void fps_weapon_inspect_populate_default_tuning(
    FpsWeaponInspectTuning *tuning)
{
    tuning->windup_duration = FPS_INSPECT_DEFAULT_WINDUP_TIME;
    tuning->spin_duration = FPS_INSPECT_DEFAULT_SPIN_TIME;
    tuning->catch_duration = FPS_INSPECT_DEFAULT_CATCH_TIME;
    tuning->recover_duration = FPS_INSPECT_DEFAULT_RECOVER_TIME;
    tuning->max_spin_degrees = FPS_INSPECT_DEFAULT_MAX_SPIN_DEG;
    tuning->lift_height = FPS_INSPECT_DEFAULT_LIFT_HEIGHT;
    tuning->roll_tilt_degrees = FPS_INSPECT_DEFAULT_TILT_DEG;
}

EngineResult fps_weapon_inspect_init(
    FpsWeaponInspect *inspect)
{
    if (!inspect) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(inspect, MATH_ZERO_I32, sizeof(*inspect));
    fps_weapon_inspect_populate_default_tuning(&inspect->tuning);
    inspect->base_rotation = quat_identity();
    inspect->current_rotation = quat_identity();
    return ENGINE_RESULT_OK;
}

EngineResult fps_weapon_inspect_init_with_tuning(
    FpsWeaponInspect *inspect,
    const FpsWeaponInspectTuning *tuning)
{
    if (!inspect || !tuning) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(inspect, MATH_ZERO_I32, sizeof(*inspect));
    inspect->tuning = *tuning;
    inspect->base_rotation = quat_identity();
    inspect->current_rotation = quat_identity();
    return ENGINE_RESULT_OK;
}

EngineResult fps_weapon_inspect_start(
    FpsWeaponInspect *inspect,
    uint32_t weapon_type,
    Vec3 base_offset,
    Quat base_rotation)
{
    if (!inspect) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    inspect->weapon_type = weapon_type;
    inspect->base_offset = base_offset;
    inspect->base_rotation = base_rotation;
    inspect->current_offset = base_offset;
    inspect->current_rotation = base_rotation;
    inspect->state = FPS_INSPECT_STATE_WINDUP;
    inspect->state_time = MATH_ZERO_F32;
    inspect->total_time = MATH_ZERO_F32;
    inspect->is_active = true;
    return ENGINE_RESULT_OK;
}

EngineResult fps_weapon_inspect_interrupt(
    FpsWeaponInspect *inspect,
    uint32_t reason)
{
    if (!inspect) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (reason == FPS_INSPECT_INTERRUPT_NONE || !inspect->is_active) {
        return ENGINE_RESULT_OK;
    }
    inspect->state = FPS_INSPECT_STATE_IDLE;
    inspect->state_time = MATH_ZERO_F32;
    inspect->total_time = MATH_ZERO_F32;
    inspect->is_active = false;
    inspect->current_offset = inspect->base_offset;
    inspect->current_rotation = inspect->base_rotation;
    return ENGINE_RESULT_OK;
}

EngineResult fps_weapon_inspect_update(
    FpsWeaponInspect *inspect,
    Vec3 base_offset,
    Quat base_rotation,
    float delta_time)
{
    if (!inspect) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    inspect->base_offset = base_offset;
    inspect->base_rotation = base_rotation;
    if (!inspect->is_active || inspect->state == FPS_INSPECT_STATE_IDLE) {
        inspect->current_offset = base_offset;
        inspect->current_rotation = base_rotation;
        return ENGINE_RESULT_OK;
    }
    inspect->state_time += delta_time;
    inspect->total_time += delta_time;
    float lift = MATH_ZERO_F32;
    float spin_angle_deg = MATH_ZERO_F32;
    float tilt_angle_deg = MATH_ZERO_F32;

    if (inspect->state == FPS_INSPECT_STATE_WINDUP) {
        float progress = inspect->tuning.windup_duration > MATH_ZERO_F32 ?
            (inspect->state_time / inspect->tuning.windup_duration) : MATH_ONE_F32;
        if (progress >= MATH_ONE_F32) {
            inspect->state = FPS_INSPECT_STATE_SPIN;
            inspect->state_time = MATH_ZERO_F32;
            progress = MATH_ONE_F32;
        }
        lift = inspect->tuning.lift_height * progress;
        tilt_angle_deg = inspect->tuning.roll_tilt_degrees * progress;
    } else if (inspect->state == FPS_INSPECT_STATE_SPIN) {
        float progress = inspect->tuning.spin_duration > MATH_ZERO_F32 ?
            (inspect->state_time / inspect->tuning.spin_duration) : MATH_ONE_F32;
        if (progress >= MATH_ONE_F32) {
            inspect->state = FPS_INSPECT_STATE_CATCH;
            inspect->state_time = MATH_ZERO_F32;
            progress = MATH_ONE_F32;
        }
        lift = inspect->tuning.lift_height;
        spin_angle_deg = inspect->tuning.max_spin_degrees * progress;
        tilt_angle_deg = inspect->tuning.roll_tilt_degrees;
    } else if (inspect->state == FPS_INSPECT_STATE_CATCH) {
        float progress = inspect->tuning.catch_duration > MATH_ZERO_F32 ?
            (inspect->state_time / inspect->tuning.catch_duration) : MATH_ONE_F32;
        if (progress >= MATH_ONE_F32) {
            inspect->state = FPS_INSPECT_STATE_RECOVER;
            inspect->state_time = MATH_ZERO_F32;
            progress = MATH_ONE_F32;
        }
        lift = inspect->tuning.lift_height * (MATH_ONE_F32 - (progress * MATH_HALF_F32));
        spin_angle_deg = inspect->tuning.max_spin_degrees;
        tilt_angle_deg = inspect->tuning.roll_tilt_degrees * (MATH_ONE_F32 - (progress * MATH_HALF_F32));
    } else if (inspect->state == FPS_INSPECT_STATE_RECOVER) {
        float progress = inspect->tuning.recover_duration > MATH_ZERO_F32 ?
            (inspect->state_time / inspect->tuning.recover_duration) : MATH_ONE_F32;
        if (progress >= MATH_ONE_F32) {
            inspect->state = FPS_INSPECT_STATE_IDLE;
            inspect->is_active = false;
            inspect->state_time = MATH_ZERO_F32;
            progress = MATH_ONE_F32;
        }
        lift = (inspect->tuning.lift_height * MATH_HALF_F32) * (MATH_ONE_F32 - progress);
        tilt_angle_deg = (inspect->tuning.roll_tilt_degrees * MATH_HALF_F32) * (MATH_ONE_F32 - progress);
    }

    Vec3 animated_offset = base_offset;
    animated_offset.y += lift;
    inspect->current_offset = animated_offset;

    Quat pitch_q = quat_from_axis_angle(vec3_create(MATH_ONE_F32, MATH_ZERO_F32, MATH_ZERO_F32), spin_angle_deg * MATH_DEG_TO_RAD_F32);
    Quat roll_q = quat_from_axis_angle(vec3_create(MATH_ZERO_F32, MATH_ZERO_F32, MATH_ONE_F32), tilt_angle_deg * MATH_DEG_TO_RAD_F32);
    Quat trick_rot = quat_mul(pitch_q, roll_q);
    inspect->current_rotation = quat_mul(base_rotation, trick_rot);

    return ENGINE_RESULT_OK;
}

EngineResult fps_weapon_inspect_get_pose(
    const FpsWeaponInspect *inspect,
    Vec3 *out_offset,
    Quat *out_rotation)
{
    if (!inspect || !out_offset || !out_rotation) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_offset = inspect->current_offset;
    *out_rotation = inspect->current_rotation;
    return ENGINE_RESULT_OK;
}

bool fps_weapon_inspect_is_inspecting(
    const FpsWeaponInspect *inspect)
{
    return inspect && inspect->is_active;
}
