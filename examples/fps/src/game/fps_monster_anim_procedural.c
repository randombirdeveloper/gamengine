#include "game/fps_monster_anim_procedural.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_defs.h"
#include "game/fps_monster_animation_defs.h"
#include "game/fps_monster_anim_procedural_defs.h"
#include "math/math_defs.h"
#include "math/quat.h"
#include "math/scalar_ops.h"
#include "math/vec3.h"

EngineResult fps_monster_anim_procedural_compute(
    uint32_t monster_kind,
    uint32_t anim_state,
    float anim_time,
    float duration,
    Mat4 *out_posture)
{
    if (out_posture == NULL || monster_kind >= FPS_MONSTER_KIND_COUNT ||
        anim_state >= FPS_MONSTER_ANIM_STATE_COUNT || !isfinite(anim_time) ||
        !isfinite(duration) || anim_time < FPS_F32_ZERO || duration <= FPS_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (anim_state == FPS_MONSTER_ANIM_STATE_DEATH) {
        float progress = fminf(anim_time / duration, FPS_F32_ONE);
        float fall_factor = sinf(progress * MATH_HALF_PI_F32);
        float pitch = -FPS_PROC_DEATH_PITCH_DEG * fall_factor;
        float drop_y = -FPS_PROC_DEATH_DROP_Y * fall_factor;
        float shift_z = -FPS_PROC_DEATH_SHIFT_Z * fall_factor;
        *out_posture = mat4_from_trs(vec3_create(FPS_F32_ZERO, drop_y, shift_z),
            quat_from_euler(math_deg_to_rad_f32(pitch), FPS_F32_ZERO, FPS_F32_ZERO), vec3_one());
        return ENGINE_RESULT_OK;
    }
    if (monster_kind >= FPS_MONSTER_GOLEM && anim_state == FPS_MONSTER_ANIM_STATE_CHASE) {
        float bob = fabsf(sinf(anim_time * FPS_PROC_WALK_FREQ)) * FPS_PROC_WALK_BOB;
        float roll = sinf(anim_time * FPS_PROC_WALK_FREQ) * FPS_PROC_WALK_ROLL_DEG;
        float yaw = sinf(anim_time * FPS_PROC_WALK_FREQ) * FPS_PROC_WALK_YAW_DEG;
        float pitch = FPS_PROC_WALK_PITCH_DEG;
        *out_posture = mat4_from_trs(vec3_create(FPS_F32_ZERO, bob, FPS_F32_ZERO),
            quat_from_euler(math_deg_to_rad_f32(pitch), math_deg_to_rad_f32(yaw), math_deg_to_rad_f32(roll)), vec3_one());
        return ENGINE_RESULT_OK;
    }
    if (monster_kind >= FPS_MONSTER_GOLEM && anim_state == FPS_MONSTER_ANIM_STATE_ATTACK) {
        float norm = fminf(anim_time / duration, FPS_F32_ONE);
        float pitch = FPS_F32_ZERO;
        float y = FPS_F32_ZERO;
        float z = FPS_F32_ZERO;
        if (norm < FPS_PROC_ATTACK_WINDUP_NORM) {
            float phase = norm / FPS_PROC_ATTACK_WINDUP_NORM;
            pitch = math_lerp_f32(FPS_F32_ZERO, FPS_PROC_ATTACK_WINDUP_PITCH, phase);
            y = math_lerp_f32(FPS_F32_ZERO, FPS_PROC_ATTACK_WINDUP_LIFT, phase);
            z = math_lerp_f32(FPS_F32_ZERO, FPS_PROC_ATTACK_WINDUP_SHIFT, phase);
        } else if (norm < FPS_PROC_ATTACK_SLAM_NORM) {
            float phase = (norm - FPS_PROC_ATTACK_WINDUP_NORM) / (FPS_PROC_ATTACK_SLAM_NORM - FPS_PROC_ATTACK_WINDUP_NORM);
            pitch = math_lerp_f32(FPS_PROC_ATTACK_WINDUP_PITCH, FPS_PROC_ATTACK_SLAM_PITCH, phase);
            y = math_lerp_f32(FPS_PROC_ATTACK_WINDUP_LIFT, FPS_PROC_ATTACK_SLAM_DROP, phase);
            z = math_lerp_f32(FPS_PROC_ATTACK_WINDUP_SHIFT, FPS_PROC_ATTACK_SLAM_REACH, phase);
        } else {
            float phase = (norm - FPS_PROC_ATTACK_SLAM_NORM) / (FPS_F32_ONE - FPS_PROC_ATTACK_SLAM_NORM);
            pitch = math_lerp_f32(FPS_PROC_ATTACK_SLAM_PITCH, FPS_F32_ZERO, phase);
            y = math_lerp_f32(FPS_PROC_ATTACK_SLAM_DROP, FPS_F32_ZERO, phase);
            z = math_lerp_f32(FPS_PROC_ATTACK_SLAM_REACH, FPS_F32_ZERO, phase);
        }
        *out_posture = mat4_from_trs(vec3_create(FPS_F32_ZERO, y, z),
            quat_from_euler(math_deg_to_rad_f32(pitch), FPS_F32_ZERO, FPS_F32_ZERO), vec3_one());
        return ENGINE_RESULT_OK;
    }
    if (monster_kind >= FPS_MONSTER_GOLEM && anim_state == FPS_MONSTER_ANIM_STATE_HIT) {
        float norm = fminf(anim_time / duration, FPS_F32_ONE);
        float wave = sinf(norm * MATH_PI_F32);
        float pitch = FPS_PROC_HIT_PITCH * wave;
        float y = FPS_PROC_HIT_LIFT * wave;
        float z = FPS_PROC_HIT_SHIFT * wave;
        *out_posture = mat4_from_trs(vec3_create(FPS_F32_ZERO, y, z),
            quat_from_euler(math_deg_to_rad_f32(pitch), FPS_F32_ZERO, FPS_F32_ZERO), vec3_one());
        return ENGINE_RESULT_OK;
    }
    *out_posture = mat4_identity();
    return ENGINE_RESULT_OK;
}
