#include "game/fps_viewmodel_anim.h"
#include <math.h>
#include <string.h>
#include "core/core_defs.h"
#include "math/math_defs.h"
#include "math/scalar_ops.h"

static FpsWeaponTrickTuning default_trick_tuning(void)
{
    return (FpsWeaponTrickTuning){
        .duration_seconds = FPS_VM_TRICK_DURATION_DEFAULT,
        .lift_height = FPS_VM_TRICK_LIFT_DEFAULT,
        .spin_turns = FPS_VM_TRICK_SPIN_TURNS_DEFAULT,
        .relax_ratio = FPS_VM_TRICK_RELAX_RATIO_DEFAULT,
        .lift_ratio = FPS_VM_TRICK_LIFT_RATIO_DEFAULT,
        .spin_ratio = FPS_VM_TRICK_SPIN_RATIO_DEFAULT,
        .catch_ratio = FPS_VM_TRICK_CATCH_RATIO_DEFAULT,
        .settle_ratio = FPS_VM_TRICK_SETTLE_RATIO_DEFAULT,
        .wrist_pitch_degrees = FPS_VM_TRICK_WRIST_PITCH_DEFAULT
    };
}

EngineResult fps_viewmodel_anim_init(FpsViewmodelAnimState *anim)
{
    if (anim == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsViewmodelAnimState zero = {0};
    *anim = zero;
    anim->state = FPS_VM_ANIM_STATE_IDLE;
    anim->duration = MATH_ZERO_F32;
    anim->anim_time = MATH_ZERO_F32;
    anim->is_playing = false;
    anim->trick_tuning = default_trick_tuning();
    return ENGINE_RESULT_OK;
}

EngineResult fps_viewmodel_anim_play(
    FpsViewmodelAnimState *anim,
    uint32_t state,
    uint32_t weapon_type,
    float duration)
{
    if (anim == NULL || state > FPS_VM_ANIM_STATE_TRICK) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    anim->state = state;
    anim->weapon_type = weapon_type;
    anim->anim_time = MATH_ZERO_F32;
    if (state == FPS_VM_ANIM_STATE_TRICK) {
        anim->trick_tuning = default_trick_tuning();
        anim->duration = (duration > MATH_ZERO_F32) ? duration : FPS_VM_TRICK_DURATION_DEFAULT;
        anim->trick_tuning.duration_seconds = anim->duration;
    } else if (duration > MATH_ZERO_F32) {
        anim->duration = duration;
    } else {
        if (state == FPS_VM_ANIM_STATE_SWING) {
            anim->duration = FPS_VM_SWING_DURATION_DEFAULT;
        } else if (state == FPS_VM_ANIM_STATE_EQUIP) {
            anim->duration = FPS_VM_EQUIP_DURATION_DEFAULT;
        } else if (state == FPS_VM_ANIM_STATE_FIRE) {
            anim->duration = FPS_VM_FIRE_DURATION_DEFAULT;
        } else if (state == FPS_VM_ANIM_STATE_RELOAD) {
            anim->duration = FPS_VM_RELOAD_DURATION_DEFAULT;
        } else {
            anim->duration = MATH_ZERO_F32;
        }
    }
    anim->is_playing = (state != FPS_VM_ANIM_STATE_IDLE && anim->duration > MATH_ZERO_F32);
    return ENGINE_RESULT_OK;
}

EngineResult fps_viewmodel_anim_play_trick(
    FpsViewmodelAnimState *anim,
    uint32_t weapon_type,
    const FpsWeaponTrickTuning *tuning)
{
    if (anim == NULL || tuning == NULL || weapon_type >= FPS_WEAPON_COUNT ||
        tuning->duration_seconds <= MATH_ZERO_F32) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    anim->state = FPS_VM_ANIM_STATE_TRICK;
    anim->weapon_type = weapon_type;
    anim->anim_time = MATH_ZERO_F32;
    anim->duration = tuning->duration_seconds;
    anim->trick_tuning = *tuning;
    anim->is_playing = true;
    return ENGINE_RESULT_OK;
}

EngineResult fps_viewmodel_anim_cancel(FpsViewmodelAnimState *anim)
{
    if (anim == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    anim->state = FPS_VM_ANIM_STATE_IDLE;
    anim->anim_time = MATH_ZERO_F32;
    anim->duration = MATH_ZERO_F32;
    anim->is_playing = false;
    return ENGINE_RESULT_OK;
}

EngineResult fps_viewmodel_anim_update(FpsViewmodelAnimState *anim, float delta_time)
{
    if (anim == NULL || !isfinite(delta_time) || delta_time < MATH_ZERO_F32) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!anim->is_playing || anim->duration <= MATH_ZERO_F32) {
        return ENGINE_RESULT_OK;
    }
    anim->anim_time += delta_time;
    if (anim->anim_time >= anim->duration) {
        anim->state = FPS_VM_ANIM_STATE_IDLE;
        anim->anim_time = MATH_ZERO_F32;
        anim->is_playing = false;
    }
    return ENGINE_RESULT_OK;
}

static void eval_swing_transform(float progress, Vec3 *out_offset, Quat *out_rot)
{
    float p = math_clamp_f32(progress, MATH_ZERO_F32, MATH_ONE_F32);
    Vec3 offset = vec3_zero();
    Vec3 euler_deg = vec3_zero();

    if (p < FPS_VM_SWING_WINDUP_RATIO) {
        float u = p / FPS_VM_SWING_WINDUP_RATIO;
        offset = vec3_create(FPS_VM_SWING_WINDUP_PULL_X * u, MATH_ZERO_F32, FPS_VM_SWING_WINDUP_PULL_Z * u);
        euler_deg = vec3_create(FPS_VM_SWING_ROT_PITCH * FPS_VM_SWING_WINDUP_ROT_RATIO * u,
            FPS_VM_SWING_ROT_YAW * FPS_VM_SWING_WINDUP_ROT_RATIO * u, FPS_VM_SWING_ROT_ROLL * FPS_VM_SWING_WINDUP_ROT_RATIO * u);
    } else if (p < FPS_VM_SWING_ACTIVE_RATIO) {
        float u = (p - FPS_VM_SWING_WINDUP_RATIO) / (FPS_VM_SWING_ACTIVE_RATIO - FPS_VM_SWING_WINDUP_RATIO);
        Vec3 start_off = vec3_create(FPS_VM_SWING_WINDUP_PULL_X, MATH_ZERO_F32, FPS_VM_SWING_WINDUP_PULL_Z);
        Vec3 end_off = vec3_create(FPS_VM_SWING_ACTIVE_SLASH_X, FPS_VM_SWING_ACTIVE_SLASH_Y, FPS_VM_SWING_ACTIVE_FORWARD);
        offset = vec3_lerp(start_off, end_off, u);
        Vec3 start_rot = vec3_create(FPS_VM_SWING_ROT_PITCH * FPS_VM_SWING_WINDUP_ROT_RATIO,
            FPS_VM_SWING_ROT_YAW * FPS_VM_SWING_WINDUP_ROT_RATIO, FPS_VM_SWING_ROT_ROLL * FPS_VM_SWING_WINDUP_ROT_RATIO);
        Vec3 end_rot = vec3_create(FPS_VM_SWING_ROT_PITCH, FPS_VM_SWING_ROT_YAW, FPS_VM_SWING_ROT_ROLL);
        euler_deg = vec3_lerp(start_rot, end_rot, u);
    } else {
        float u = (p - FPS_VM_SWING_ACTIVE_RATIO) / (MATH_ONE_F32 - FPS_VM_SWING_ACTIVE_RATIO);
        Vec3 start_off = vec3_create(FPS_VM_SWING_ACTIVE_SLASH_X, FPS_VM_SWING_ACTIVE_SLASH_Y, FPS_VM_SWING_ACTIVE_FORWARD);
        offset = vec3_lerp(start_off, vec3_zero(), u);
        Vec3 start_rot = vec3_create(FPS_VM_SWING_ROT_PITCH, FPS_VM_SWING_ROT_YAW, FPS_VM_SWING_ROT_ROLL);
        euler_deg = vec3_lerp(start_rot, vec3_zero(), u);
    }

    *out_offset = offset;
    *out_rot = quat_from_euler(
        math_deg_to_rad_f32(euler_deg.x),
        math_deg_to_rad_f32(euler_deg.y),
        math_deg_to_rad_f32(euler_deg.z));
}

static float calc_smoothstep(float t)
{
    float c = math_clamp_f32(t, MATH_ZERO_F32, MATH_ONE_F32);
    return c * c * (FPS_VM_TRICK_SMOOTH_FACTOR_THREE - FPS_VM_TRICK_SMOOTH_FACTOR_TWO * c);
}

static void eval_trick_transforms(
    const FpsViewmodelAnimState *anim,
    Vec3 *out_w_off,
    Quat *out_w_rot,
    Vec3 *out_a_off,
    Quat *out_a_rot)
{
    if (anim->duration <= MATH_ZERO_F32 || anim->anim_time >= anim->duration) {
        *out_w_off = vec3_zero();
        *out_w_rot = quat_identity();
        *out_a_off = vec3_zero();
        *out_a_rot = quat_identity();
        return;
    }
    const FpsWeaponTrickTuning *t = &anim->trick_tuning;
    float p = math_clamp_f32(anim->anim_time / anim->duration, MATH_ZERO_F32, MATH_ONE_F32);
    float r1 = t->relax_ratio;
    float r2 = r1 + t->lift_ratio;
    float r3 = r2 + t->spin_ratio;
    float r4 = r3 + t->catch_ratio;

    if (p < r1 && r1 > MATH_ZERO_F32) {
        float s = calc_smoothstep(p / r1);
        *out_w_off = vec3_zero();
        *out_w_rot = quat_identity();
        *out_a_off = vec3_create(MATH_ZERO_F32, FPS_VM_TRICK_ARM_DIP_Y * s, MATH_ZERO_F32);
        *out_a_rot = quat_from_euler(math_deg_to_rad_f32(t->wrist_pitch_degrees * s), MATH_ZERO_F32, MATH_ZERO_F32);
    } else if (p < r2 && t->lift_ratio > MATH_ZERO_F32) {
        float s = calc_smoothstep((p - r1) / t->lift_ratio);
        float inv_s = MATH_ONE_F32 - s;
        *out_w_off = vec3_create(MATH_ZERO_F32, t->lift_height * s, FPS_VM_TRICK_FORWARD_Z * s);
        *out_w_rot = quat_identity();
        *out_a_off = vec3_create(MATH_ZERO_F32, FPS_VM_TRICK_ARM_DIP_Y * inv_s, MATH_ZERO_F32);
        *out_a_rot = quat_from_euler(math_deg_to_rad_f32(t->wrist_pitch_degrees * inv_s), MATH_ZERO_F32, MATH_ZERO_F32);
    } else if (p < r3 && t->spin_ratio > MATH_ZERO_F32) {
        float s = calc_smoothstep((p - r2) / t->spin_ratio);
        float roll_deg = t->spin_turns * FPS_VM_TRICK_DEGREES_PER_TURN * s;
        *out_w_off = vec3_create(MATH_ZERO_F32, t->lift_height, FPS_VM_TRICK_FORWARD_Z);
        *out_w_rot = quat_from_euler(MATH_ZERO_F32, MATH_ZERO_F32, math_deg_to_rad_f32(roll_deg));
        *out_a_off = vec3_create(MATH_ZERO_F32, FPS_VM_TRICK_ARM_HOLD_Y, MATH_ZERO_F32);
        *out_a_rot = quat_identity();
    } else if (p < r4 && t->catch_ratio > MATH_ZERO_F32) {
        float s = calc_smoothstep((p - r3) / t->catch_ratio);
        float inv_s = MATH_ONE_F32 - s;
        *out_w_off = vec3_create(MATH_ZERO_F32, t->lift_height * inv_s, FPS_VM_TRICK_FORWARD_Z * inv_s);
        *out_w_rot = quat_identity();
        *out_a_off = vec3_create(MATH_ZERO_F32, FPS_VM_TRICK_ARM_DIP_Y * s, MATH_ZERO_F32);
        *out_a_rot = quat_from_euler(math_deg_to_rad_f32(t->wrist_pitch_degrees * FPS_VM_TRICK_CATCH_WRIST_SCALE * s), MATH_ZERO_F32, MATH_ZERO_F32);
    } else {
        float u = (t->settle_ratio > MATH_ZERO_F32) ? (p - r4) / t->settle_ratio : MATH_ONE_F32;
        float s = calc_smoothstep(u);
        float inv_s = MATH_ONE_F32 - s;
        *out_w_off = vec3_zero();
        *out_w_rot = quat_identity();
        *out_a_off = vec3_create(MATH_ZERO_F32, FPS_VM_TRICK_ARM_DIP_Y * inv_s, MATH_ZERO_F32);
        *out_a_rot = quat_from_euler(math_deg_to_rad_f32(t->wrist_pitch_degrees * FPS_VM_TRICK_CATCH_WRIST_SCALE * inv_s), MATH_ZERO_F32, MATH_ZERO_F32);
    }
}

EngineResult fps_viewmodel_anim_get_transform(
    const FpsViewmodelAnimState *anim,
    Vec3 *out_offset,
    Quat *out_rotation)
{
    Vec3 dummy_arms_offset = vec3_zero();
    Quat dummy_arms_rotation = quat_identity();
    return fps_viewmodel_anim_get_transforms(anim, out_offset, out_rotation,
        &dummy_arms_offset, &dummy_arms_rotation);
}

EngineResult fps_viewmodel_anim_get_transforms(
    const FpsViewmodelAnimState *anim,
    Vec3 *out_weapon_offset,
    Quat *out_weapon_rotation,
    Vec3 *out_arms_offset,
    Quat *out_arms_rotation)
{
    if (anim == NULL || out_weapon_offset == NULL || out_weapon_rotation == NULL ||
        out_arms_offset == NULL || out_arms_rotation == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_weapon_offset = vec3_zero();
    *out_weapon_rotation = quat_identity();
    *out_arms_offset = vec3_zero();
    *out_arms_rotation = quat_identity();
    if (!anim->is_playing || anim->duration <= MATH_ZERO_F32) {
        return ENGINE_RESULT_OK;
    }
    float progress = anim->anim_time / anim->duration;
    if (anim->state == FPS_VM_ANIM_STATE_SWING) {
        eval_swing_transform(progress, out_weapon_offset, out_weapon_rotation);
        *out_arms_offset = *out_weapon_offset;
        *out_arms_rotation = *out_weapon_rotation;
    } else if (anim->state == FPS_VM_ANIM_STATE_EQUIP) {
        float u = MATH_ONE_F32 - math_clamp_f32(progress, MATH_ZERO_F32, MATH_ONE_F32);
        *out_weapon_offset = vec3_create(MATH_ZERO_F32, FPS_VM_EQUIP_LOWER_Y * u, MATH_ZERO_F32);
        *out_arms_offset = *out_weapon_offset;
    } else if (anim->state == FPS_VM_ANIM_STATE_RELOAD) {
        float u = sinf(MATH_PI_F32 * math_clamp_f32(progress, MATH_ZERO_F32, MATH_ONE_F32));
        *out_weapon_offset = vec3_create(MATH_ZERO_F32, FPS_VM_RELOAD_LOWER_Y * u, MATH_ZERO_F32);
        *out_weapon_rotation = quat_from_euler(MATH_ZERO_F32, MATH_ZERO_F32, math_deg_to_rad_f32(FPS_VM_RELOAD_ROT_ROLL * u));
        *out_arms_offset = *out_weapon_offset;
        *out_arms_rotation = *out_weapon_rotation;
    } else if (anim->state == FPS_VM_ANIM_STATE_FIRE) {
        float u = MATH_ONE_F32 - math_clamp_f32(progress, MATH_ZERO_F32, MATH_ONE_F32);
        *out_weapon_offset = vec3_create(MATH_ZERO_F32, MATH_ZERO_F32, FPS_VM_FIRE_KICK_Z * u);
        *out_weapon_rotation = quat_from_euler(-math_deg_to_rad_f32(FPS_VM_FIRE_PITCH_DEG * u), MATH_ZERO_F32, MATH_ZERO_F32);
        *out_arms_offset = *out_weapon_offset;
        *out_arms_rotation = *out_weapon_rotation;
    } else if (anim->state == FPS_VM_ANIM_STATE_TRICK) {
        eval_trick_transforms(anim, out_weapon_offset, out_weapon_rotation, out_arms_offset, out_arms_rotation);
    }
    return ENGINE_RESULT_OK;
}
