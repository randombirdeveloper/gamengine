#include "animation/test_two_bone_ik.h"
#include "animation/test_two_bone_ik_defs.h"
#include <math.h>
#include "animation/two_bone_ik.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "math/scalar_ops.h"
#include "memory/tracking_allocator.h"

static void test_ik_nominal_and_pole(TestCaseContext *context)
{
    TwoBoneIkChain chain = {0};
    Vec3 root = vec3_zero();
    Vec3 mid = vec3_create(ANIM_F32_ZERO, -TEST_IK_UPPER_LEN, ANIM_F32_ZERO);
    Vec3 end = vec3_create(ANIM_F32_ZERO, -TEST_IK_UPPER_LEN, TEST_IK_LOWER_LEN);
    TEST_CHECK_OK(context, two_bone_ik_init_chain(&chain, root, mid, end));
    TEST_CHECK_FLOAT_NEAR(context, chain.upper_length, TEST_IK_UPPER_LEN, TEST_IK_EPSILON);
    TEST_CHECK_FLOAT_NEAR(context, chain.lower_length, TEST_IK_LOWER_LEN, TEST_IK_EPSILON);

    TwoBoneIkTarget target = {
        vec3_create(ANIM_F32_ZERO, ANIM_F32_ZERO, TEST_IK_REACH_TARGET_Z),
        vec3_create(ANIM_F32_ZERO, -ANIM_F32_ONE, ANIM_F32_ZERO),
        quat_identity(),
        ANIM_F32_ONE
    };
    TwoBoneIkResult res_down = {0};
    TEST_CHECK_OK(context, two_bone_ik_solve(&chain, &target, &res_down));
    TEST_CHECK_FALSE(context, res_down.reach_clamped);
    TEST_CHECK_FLOAT_NEAR(context, vec3_distance(res_down.solved_end_position, target.target_position), ANIM_F32_ZERO, TEST_IK_EPSILON);
    TEST_CHECK_FLOAT_NEAR(context, vec3_distance(root, res_down.solved_mid_position), TEST_IK_UPPER_LEN, TEST_IK_EPSILON);
    TEST_CHECK_FLOAT_NEAR(context, vec3_distance(res_down.solved_mid_position, res_down.solved_end_position), TEST_IK_LOWER_LEN, TEST_IK_EPSILON);
    TEST_CHECK_TRUE(context, res_down.solved_mid_position.y < ANIM_F32_ZERO);

    target.pole_vector = vec3_create(ANIM_F32_ONE, ANIM_F32_ZERO, ANIM_F32_ZERO);
    TwoBoneIkResult res_right = {0};
    TEST_CHECK_OK(context, two_bone_ik_solve(&chain, &target, &res_right));
    TEST_CHECK_TRUE(context, res_right.solved_mid_position.x > ANIM_F32_ZERO);

    target.weight = ANIM_F32_ZERO;
    TwoBoneIkResult res_zero = {0};
    TEST_CHECK_OK(context, two_bone_ik_solve(&chain, &target, &res_zero));
    TEST_CHECK_FLOAT_NEAR(context, vec3_distance(res_zero.solved_end_position, end), ANIM_F32_ZERO, TEST_IK_EPSILON);
}

static void test_ik_limits_and_wrist(TestCaseContext *context)
{
    TwoBoneIkChain chain = {0};
    Vec3 root = vec3_zero();
    Vec3 mid = vec3_create(ANIM_F32_ZERO, -TEST_IK_UPPER_LEN, ANIM_F32_ZERO);
    Vec3 end = vec3_create(ANIM_F32_ZERO, -TEST_IK_UPPER_LEN, TEST_IK_LOWER_LEN);
    TEST_CHECK_OK(context, two_bone_ik_init_chain(&chain, root, mid, end));

    TwoBoneIkTarget target = {
        vec3_create(ANIM_F32_ZERO, ANIM_F32_ZERO, TEST_IK_OVERREACH_Z),
        vec3_create(ANIM_F32_ZERO, -ANIM_F32_ONE, ANIM_F32_ZERO),
        quat_from_euler(ANIM_F32_ZERO, ANIM_F32_ZERO, math_deg_to_rad_f32(TEST_IK_TWIST_EXCESS_DEG)),
        ANIM_F32_ONE
    };
    TwoBoneIkResult res = {0};
    TEST_CHECK_OK(context, two_bone_ik_solve(&chain, &target, &res));
    TEST_CHECK_TRUE(context, res.reach_clamped);
    TEST_CHECK_TRUE(context, res.wrist_clamped);
    float max_len = (chain.upper_length + chain.lower_length) * chain.max_reach_ratio;
    TEST_CHECK_FLOAT_NEAR(context, vec3_distance(root, res.solved_end_position), max_len, TEST_IK_EPSILON);
}

static void test_ik_pose_and_guards(TestCaseContext *context)
{
    TrackingAllocator tracker = {0};
    Allocator *alloc = NULL;
    TEST_CHECK_OK(context, tracking_allocator_init(&tracker, context->allocator, &alloc));

    SkeletonPose *pose = NULL;
    TEST_CHECK_OK(context, skeleton_pose_create(alloc, TEST_IK_JOINT_COUNT, &pose));
    SkelJoint joints[TEST_IK_JOINT_COUNT] = {0};
    joints[TEST_IK_JOINT_ROOT].parent_index = SKELETON_NO_PARENT;
    joints[TEST_IK_JOINT_ROOT].inverse_bind_matrix = mat4_identity();
    joints[TEST_IK_JOINT_MID].parent_index = (int32_t)TEST_IK_JOINT_ROOT;
    joints[TEST_IK_JOINT_MID].inverse_bind_matrix = mat4_identity();
    joints[TEST_IK_JOINT_END].parent_index = (int32_t)TEST_IK_JOINT_MID;
    joints[TEST_IK_JOINT_END].inverse_bind_matrix = mat4_identity();
    AssetSkeleton skel = {0};
    skel.joint_count = TEST_IK_JOINT_COUNT;
    skel.joints = joints;
    TEST_CHECK_OK(context, skeleton_pose_reset_to_bind(pose, &skel));

    TwoBoneIkChain chain = {0};
    TEST_CHECK_OK(context, two_bone_ik_init_chain(&chain, vec3_zero(),
        vec3_create(ANIM_F32_ZERO, -TEST_IK_UPPER_LEN, ANIM_F32_ZERO),
        vec3_create(ANIM_F32_ZERO, -TEST_IK_UPPER_LEN, TEST_IK_LOWER_LEN)));
    TwoBoneIkTarget target = {
        vec3_create(ANIM_F32_ZERO, ANIM_F32_ZERO, TEST_IK_REACH_TARGET_Z),
        vec3_create(ANIM_F32_ZERO, -ANIM_F32_ONE, ANIM_F32_ZERO),
        quat_identity(),
        ANIM_F32_ONE
    };
    TwoBoneIkResult res = {0};
    TEST_CHECK_OK(context, two_bone_ik_solve(&chain, &target, &res));
    TEST_CHECK_OK(context, two_bone_ik_apply_to_pose(pose, &skel, TEST_IK_JOINT_ROOT, TEST_IK_JOINT_MID, TEST_IK_JOINT_END, &res));

    TEST_CHECK_RESULT(context, two_bone_ik_init_chain(NULL, vec3_zero(), vec3_zero(), vec3_zero()), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, two_bone_ik_init_chain(&chain, vec3_zero(), vec3_zero(), vec3_zero()), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, two_bone_ik_solve(NULL, &target, &res), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, two_bone_ik_solve(&chain, NULL, &res), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, two_bone_ik_solve(&chain, &target, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, two_bone_ik_apply_to_pose(NULL, &skel, TEST_IK_JOINT_ROOT, TEST_IK_JOINT_MID, TEST_IK_JOINT_END, &res), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, two_bone_ik_apply_to_pose(pose, &skel, TEST_IK_JOINT_COUNT, TEST_IK_JOINT_MID, TEST_IK_JOINT_END, &res), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(context, skeleton_pose_destroy(pose));
    TEST_CHECK_U64_EQ(context, (uint64_t)tracking_allocator_active_bytes(&tracker), U64_ZERO);
}

static const TestCaseDesc IK_CASES[] = {
    {TEST_CASE_IK_NOMINAL_AND_POLE, test_ik_nominal_and_pole},
    {TEST_CASE_IK_LIMITS_AND_WRIST, test_ik_limits_and_wrist},
    {TEST_CASE_IK_POSE_AND_GUARDS, test_ik_pose_and_guards}
};

static const TestSuiteDesc IK_SUITE = {
    TEST_TWO_BONE_IK_SUITE,
    IK_CASES,
    sizeof(IK_CASES) / sizeof(IK_CASES[INDEX_FIRST])
};

void test_two_bone_ik_register_suite(TestRunner *runner)
{
    engine_result_ignore(test_runner_register_suite(runner, &IK_SUITE));
}
