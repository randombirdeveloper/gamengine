#ifndef ANIMATION_TWO_BONE_IK_H
#define ANIMATION_TWO_BONE_IK_H

#include <stdbool.h>
#include <stdint.h>
#include "animation/skeleton_pose.h"
#include "animation/two_bone_ik_defs.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "math/quat.h"
#include "math/vec3.h"

typedef struct TwoBoneIkChain {
    Vec3 root_position;
    Vec3 mid_position;
    Vec3 end_position;
    float upper_length;
    float lower_length;
    float max_reach_ratio;
    float max_wrist_twist_deg;
} TwoBoneIkChain;

typedef struct TwoBoneIkTarget {
    Vec3 target_position;
    Vec3 pole_vector;
    Quat target_wrist_rotation;
    float weight;
} TwoBoneIkTarget;

typedef struct TwoBoneIkResult {
    Vec3 solved_mid_position;
    Vec3 solved_end_position;
    Quat upper_rotation;
    Quat lower_rotation;
    Quat wrist_rotation;
    float effective_weight;
    bool reach_clamped;
    bool wrist_clamped;
} TwoBoneIkResult;

ENGINE_NODISCARD EngineResult two_bone_ik_init_chain(
    TwoBoneIkChain *out_chain,
    Vec3 root_position,
    Vec3 mid_position,
    Vec3 end_position);

ENGINE_NODISCARD EngineResult two_bone_ik_solve(
    const TwoBoneIkChain *chain,
    const TwoBoneIkTarget *target,
    TwoBoneIkResult *out_result);

ENGINE_NODISCARD EngineResult two_bone_ik_apply_to_pose(
    SkeletonPose *pose,
    const AssetSkeleton *skeleton,
    uint32_t root_joint,
    uint32_t mid_joint,
    uint32_t end_joint,
    const TwoBoneIkResult *ik_result);

#endif
