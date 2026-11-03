#include "animation/two_bone_ik.h"
#include <math.h>
#include <stddef.h>
#include "core/core_defs.h"
#include "math/scalar_ops.h"

static Quat rotation_between_vectors(Vec3 from, Vec3 to)
{
    Vec3 f = vec3_normalize(from);
    Vec3 t = vec3_normalize(to);
    float dot = math_clamp_f32(vec3_dot(f, t), -ANIM_F32_ONE, ANIM_F32_ONE);
    if (dot > (ANIM_F32_ONE - TWO_BONE_IK_EPSILON)) {
        return quat_identity();
    }
    if (dot < (-ANIM_F32_ONE + TWO_BONE_IK_EPSILON)) {
        Vec3 ortho = (fabsf(f.y) < TWO_BONE_IK_UP_DOT_THRESHOLD) ?
            vec3_create(ANIM_F32_ZERO, ANIM_F32_ONE, ANIM_F32_ZERO) :
            vec3_create(ANIM_F32_ONE, ANIM_F32_ZERO, ANIM_F32_ZERO);
        Vec3 axis = vec3_normalize(vec3_cross(f, ortho));
        return quat_from_axis_angle(axis, MATH_PI_F32);
    }
    Vec3 cross = vec3_cross(f, t);
    float s = sqrtf((ANIM_F32_ONE + dot) * TWO_BONE_IK_TWO_FACTOR);
    float inv_s = ANIM_F32_ONE / s;
    return quat_normalize(quat_create(cross.x * inv_s, cross.y * inv_s, cross.z * inv_s, s * ANIM_F32_HALF));
}

EngineResult two_bone_ik_init_chain(
    TwoBoneIkChain *out_chain, Vec3 root_position, Vec3 mid_position, Vec3 end_position)
{
    if (out_chain == NULL ||
        !isfinite(root_position.x) || !isfinite(root_position.y) || !isfinite(root_position.z) ||
        !isfinite(mid_position.x) || !isfinite(mid_position.y) || !isfinite(mid_position.z) ||
        !isfinite(end_position.x) || !isfinite(end_position.y) || !isfinite(end_position.z)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float upper = vec3_distance(root_position, mid_position);
    float lower = vec3_distance(mid_position, end_position);
    if (upper <= TWO_BONE_IK_EPSILON || lower <= TWO_BONE_IK_EPSILON) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    TwoBoneIkChain ch = {0};
    ch.root_position = root_position;
    ch.mid_position = mid_position;
    ch.end_position = end_position;
    ch.upper_length = upper;
    ch.lower_length = lower;
    ch.max_reach_ratio = TWO_BONE_IK_DEFAULT_MAX_REACH_RATIO;
    ch.max_wrist_twist_deg = TWO_BONE_IK_DEFAULT_MAX_WRIST_DEG;
    *out_chain = ch;
    return ENGINE_RESULT_OK;
}

EngineResult two_bone_ik_solve(
    const TwoBoneIkChain *chain, const TwoBoneIkTarget *target, TwoBoneIkResult *out_result)
{
    if (chain == NULL || target == NULL || out_result == NULL ||
        !isfinite(chain->upper_length) || !isfinite(chain->lower_length) ||
        chain->upper_length <= TWO_BONE_IK_EPSILON || chain->lower_length <= TWO_BONE_IK_EPSILON ||
        !isfinite(target->target_position.x) || !isfinite(target->target_position.y) || !isfinite(target->target_position.z) ||
        !isfinite(target->pole_vector.x) || !isfinite(target->pole_vector.y) || !isfinite(target->pole_vector.z) ||
        !isfinite(target->weight)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    TwoBoneIkResult res = {0};
    float w = math_clamp_f32(target->weight, ANIM_F32_ZERO, ANIM_F32_ONE);
    res.effective_weight = w;

    float a = chain->upper_length;
    float b = chain->lower_length;
    float ratio = (chain->max_reach_ratio > TWO_BONE_IK_MIN_REACH_RATIO) ?
        math_clamp_f32(chain->max_reach_ratio, TWO_BONE_IK_MIN_REACH_RATIO, TWO_BONE_IK_MAX_REACH_RATIO_CAP) :
        TWO_BONE_IK_DEFAULT_MAX_REACH_RATIO;
    float max_reach = (a + b) * ratio;
    float min_reach = fabsf(a - b) + TWO_BONE_IK_MIN_DIST_OFFSET;

    Vec3 to_target = vec3_sub(target->target_position, chain->root_position);
    float raw_dist = vec3_length(to_target);
    float dist = raw_dist;
    if (raw_dist > max_reach) {
        res.reach_clamped = true;
        dist = max_reach;
    } else if (raw_dist < min_reach) {
        dist = min_reach;
    }

    Vec3 dir = (raw_dist > TWO_BONE_IK_EPSILON) ?
        vec3_scale(to_target, ANIM_F32_ONE / raw_dist) :
        vec3_create(ANIM_F32_ZERO, ANIM_F32_ZERO, ANIM_F32_ONE);
    Vec3 clamped_end = vec3_add(chain->root_position, vec3_scale(dir, dist));

    float cos_a = math_clamp_f32((a * a + dist * dist - b * b) / (TWO_BONE_IK_TWO_FACTOR * a * dist), -ANIM_F32_ONE, ANIM_F32_ONE);
    float sin_a = sqrtf(fmaxf(ANIM_F32_ZERO, ANIM_F32_ONE - cos_a * cos_a));

    Vec3 pole_perp = vec3_sub(target->pole_vector, vec3_scale(dir, vec3_dot(target->pole_vector, dir)));
    if (vec3_length_sq(pole_perp) <= TWO_BONE_IK_EPSILON) {
        Vec3 fallback = (fabsf(dir.y) < TWO_BONE_IK_UP_DOT_THRESHOLD) ?
            vec3_create(ANIM_F32_ZERO, -ANIM_F32_ONE, ANIM_F32_ZERO) :
            vec3_create(ANIM_F32_ONE, ANIM_F32_ZERO, ANIM_F32_ZERO);
        pole_perp = vec3_cross(dir, fallback);
    }
    Vec3 bend_dir = vec3_normalize(pole_perp);

    Vec3 ik_mid = vec3_add(chain->root_position, vec3_add(vec3_scale(dir, a * cos_a), vec3_scale(bend_dir, a * sin_a)));
    Vec3 mid_to_end = vec3_sub(clamped_end, ik_mid);
    float mte_len = vec3_length(mid_to_end);
    Vec3 lower_dir = (mte_len > TWO_BONE_IK_EPSILON) ? vec3_scale(mid_to_end, ANIM_F32_ONE / mte_len) : dir;
    Vec3 ik_end = vec3_add(ik_mid, vec3_scale(lower_dir, b));

    res.solved_mid_position = vec3_lerp(chain->mid_position, ik_mid, w);
    res.solved_end_position = vec3_lerp(chain->end_position, ik_end, w);

    Vec3 ref_upper = vec3_sub(chain->mid_position, chain->root_position);
    Vec3 ref_lower = vec3_sub(chain->end_position, chain->mid_position);
    Vec3 cur_upper = vec3_sub(res.solved_mid_position, chain->root_position);
    Vec3 cur_lower = vec3_sub(res.solved_end_position, res.solved_mid_position);

    res.upper_rotation = rotation_between_vectors(ref_upper, cur_upper);
    res.lower_rotation = rotation_between_vectors(ref_lower, cur_lower);

    Quat desired_wrist = quat_normalize(target->target_wrist_rotation);
    float max_twist = (chain->max_wrist_twist_deg > ANIM_F32_ZERO) ? chain->max_wrist_twist_deg : TWO_BONE_IK_DEFAULT_MAX_WRIST_DEG;
    float q_dot = fabsf(quat_dot(res.lower_rotation, desired_wrist));
    float angle_rad = TWO_BONE_IK_TWO_FACTOR * acosf(math_clamp_f32(q_dot, ANIM_F32_ZERO, ANIM_F32_ONE));
    float max_rad = math_deg_to_rad_f32(max_twist);
    if (angle_rad > max_rad && angle_rad > TWO_BONE_IK_EPSILON) {
        res.wrist_clamped = true;
        desired_wrist = quat_slerp(res.lower_rotation, desired_wrist, max_rad / angle_rad);
    }
    res.wrist_rotation = quat_slerp(quat_identity(), desired_wrist, w);

    *out_result = res;
    return ENGINE_RESULT_OK;
}

EngineResult two_bone_ik_apply_to_pose(
    SkeletonPose *pose, const AssetSkeleton *skeleton, uint32_t root_joint,
    uint32_t mid_joint, uint32_t end_joint, const TwoBoneIkResult *ik_result)
{
    if (pose == NULL || skeleton == NULL || ik_result == NULL ||
        root_joint >= pose->joint_count || mid_joint >= pose->joint_count || end_joint >= pose->joint_count ||
        pose->joint_count != skeleton->joint_count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    pose->local_transforms[root_joint].rotation = quat_normalize(
        quat_mul(pose->local_transforms[root_joint].rotation, ik_result->upper_rotation));
    pose->local_transforms[mid_joint].rotation = quat_normalize(
        quat_mul(pose->local_transforms[mid_joint].rotation, ik_result->lower_rotation));
    pose->local_transforms[end_joint].rotation = quat_normalize(
        quat_mul(pose->local_transforms[end_joint].rotation, ik_result->wrist_rotation));
    return skeleton_pose_evaluate_globals(pose, skeleton);
}
