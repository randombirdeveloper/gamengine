#ifndef TEST_ANIMATION_TWO_BONE_IK_DEFS_H
#define TEST_ANIMATION_TWO_BONE_IK_DEFS_H

#include "animation/animation_defs.h"

#define TEST_TWO_BONE_IK_SUITE "animation.two_bone_ik"
#define TEST_CASE_IK_NOMINAL_AND_POLE "nominal_reach_and_pole_vector"
#define TEST_CASE_IK_LIMITS_AND_WRIST "reach_limit_and_wrist_clamp"
#define TEST_CASE_IK_POSE_AND_GUARDS "pose_application_and_guards"

#define TEST_IK_UPPER_LEN 0.35f
#define TEST_IK_LOWER_LEN 0.30f
#define TEST_IK_REACH_TARGET_Z 0.45f
#define TEST_IK_OVERREACH_Z 2.0f
#define TEST_IK_EPSILON 0.005f
#define TEST_IK_TWIST_EXCESS_DEG 150.0f
#define TEST_IK_JOINT_COUNT 3U
#define TEST_IK_JOINT_ROOT 0U
#define TEST_IK_JOINT_MID 1U
#define TEST_IK_JOINT_END 2U

#endif
