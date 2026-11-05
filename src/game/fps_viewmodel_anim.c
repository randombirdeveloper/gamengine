#include "game/fps_viewmodel_anim.h"
#include <math.h>
#include <string.h>
#include "core/core_defs.h"
#include "math/math_defs.h"
#include "math/scalar_ops.h"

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
    if (duration > MATH_ZERO_F32) {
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
        } else if (state == FPS_VM_ANIM_STATE_TRICK) {
            anim->duration = FPS_VM_EQUIP_DURATION_DEFAULT;
        } else {
            anim->duration = MATH_ZERO_F32;
        }
    }
    anim->is_playing = (state != FPS_VM_ANIM_STATE_IDLE && anim->duration > MATH_ZERO_F32);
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

EngineResult fps_viewmodel_anim_get_transform(
    const FpsViewmodelAnimState *anim,
    Vec3 *out_offset,
    Quat *out_rotation)
{
    if (anim == NULL || out_offset == NULL || out_rotation == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_offset = vec3_zero();
    *out_rotation = quat_identity();
    if (!anim->is_playing || anim->duration <= MATH_ZERO_F32) {
        return ENGINE_RESULT_OK;
    }

    float progress = anim->anim_time / anim->duration;
    if (anim->state == FPS_VM_ANIM_STATE_SWING) {
        eval_swing_transform(progress, out_offset, out_rotation);
    } else if (anim->state == FPS_VM_ANIM_STATE_EQUIP) {
        float u = MATH_ONE_F32 - math_clamp_f32(progress, MATH_ZERO_F32, MATH_ONE_F32);
        *out_offset = vec3_create(MATH_ZERO_F32, FPS_VM_EQUIP_LOWER_Y * u, MATH_ZERO_F32);
    } else if (anim->state == FPS_VM_ANIM_STATE_RELOAD) {
        float u = sinf(MATH_PI_F32 * math_clamp_f32(progress, MATH_ZERO_F32, MATH_ONE_F32));
        *out_offset = vec3_create(MATH_ZERO_F32, FPS_VM_RELOAD_LOWER_Y * u, MATH_ZERO_F32);
        *out_rotation = quat_from_euler(MATH_ZERO_F32, MATH_ZERO_F32, math_deg_to_rad_f32(FPS_VM_RELOAD_ROT_ROLL * u));
    } else if (anim->state == FPS_VM_ANIM_STATE_FIRE) {
        float u = MATH_ONE_F32 - math_clamp_f32(progress, MATH_ZERO_F32, MATH_ONE_F32);
        *out_offset = vec3_create(MATH_ZERO_F32, MATH_ZERO_F32, FPS_VM_FIRE_KICK_Z * u);
        *out_rotation = quat_from_euler(-math_deg_to_rad_f32(FPS_VM_FIRE_PITCH_DEG * u), MATH_ZERO_F32, MATH_ZERO_F32);
    } else if (anim->state == FPS_VM_ANIM_STATE_TRICK) {
        float u = math_clamp_f32(progress, MATH_ZERO_F32, MATH_ONE_F32);
        float arc = sinf(MATH_PI_F32 * FPS_VM_TRICK_ARC_PI_SCALE * u);
        *out_offset = vec3_create(MATH_ZERO_F32, FPS_VM_TRICK_LIFT_Y * arc, FPS_VM_TRICK_FORWARD_Z * arc);
        *out_rotation = quat_from_euler(math_deg_to_rad_f32(FPS_VM_TRICK_ROTATION_DEGREES * u),
            MATH_ZERO_F32, math_deg_to_rad_f32(FPS_VM_TRICK_ROTATION_DEGREES * u));
    }
    return ENGINE_RESULT_OK;
}
