#include "animation/test_skeleton_pose.h"
#include <string.h>
#include <math.h>
#include "animation/skeleton_pose.h"
#include "animation/test_skeleton_pose_defs.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"
#include "memory/failing_allocator.h"

static void init_test_skeleton(AssetSkeleton *skel, SkelJoint *joints, SkelSocket *sockets)
{
    joints[INDEX_FIRST].name[INDEX_FIRST] = 'r';
    joints[INDEX_FIRST].parent_index = SKELETON_NO_PARENT;
    joints[INDEX_FIRST].inverse_bind_matrix = mat4_identity();

    joints[U32_ONE].name[INDEX_FIRST] = 'h';
    joints[U32_ONE].parent_index = (int32_t)INDEX_FIRST;
    joints[U32_ONE].inverse_bind_matrix = mat4_identity();

    sockets[INDEX_FIRST].name[INDEX_FIRST] = 'm';
    sockets[INDEX_FIRST].joint_index = U32_ONE;
    sockets[INDEX_FIRST].relative_transform = mat4_from_translation(vec3_create(0.0f, 1.0f, 0.0f));

    skel->joint_count = TEST_SKELETON_POSE_JOINTS;
    skel->joints = joints;
    skel->socket_count = TEST_SKELETON_POSE_SOCKETS;
    skel->sockets = sockets;
}

static void test_skeleton_pose_nominal_eval_and_leak(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    SkelJoint joints[TEST_SKELETON_POSE_JOINTS] = {0};
    SkelSocket sockets[TEST_SKELETON_POSE_SOCKETS] = {0};
    AssetSkeleton skel = {0};
    init_test_skeleton(&skel, joints, sockets);

    SkeletonPose *pose = NULL;
    TEST_CHECK_OK(ctx, skeleton_pose_create(tracked, TEST_SKELETON_POSE_JOINTS, &pose));
    TEST_CHECK_TRUE(ctx, pose != NULL);

    TEST_CHECK_OK(ctx, skeleton_pose_reset_to_bind(pose, &skel));
    TEST_CHECK_FLOAT_NEAR(ctx, pose->palette_matrices[INDEX_FIRST].m[INDEX_FIRST], 1.0f, TEST_SKELETON_POSE_TOLERANCE);
    TEST_CHECK_FLOAT_NEAR(ctx, pose->palette_matrices[U32_ONE].m[INDEX_FIRST], 1.0f, TEST_SKELETON_POSE_TOLERANCE);

    Mat4 socket_xf = mat4_zero();
    TEST_CHECK_OK(ctx, skeleton_pose_get_socket_transform(pose, &skel, INDEX_FIRST, &socket_xf));
    TEST_CHECK_FLOAT_NEAR(ctx, socket_xf.m[13], 1.0f, TEST_SKELETON_POSE_TOLERANCE);

    TEST_CHECK_OK(ctx, skeleton_pose_destroy(pose));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_skeleton_pose_blend_and_guards(TestCaseContext *ctx)
{
    SkeletonPose *pose_a = NULL;
    SkeletonPose *pose_b = NULL;
    SkeletonPose *pose_res = NULL;
    TEST_CHECK_OK(ctx, skeleton_pose_create(ctx->allocator, TEST_SKELETON_POSE_JOINTS, &pose_a));
    TEST_CHECK_OK(ctx, skeleton_pose_create(ctx->allocator, TEST_SKELETON_POSE_JOINTS, &pose_b));
    TEST_CHECK_OK(ctx, skeleton_pose_create(ctx->allocator, TEST_SKELETON_POSE_JOINTS, &pose_res));

    pose_a->local_transforms[INDEX_FIRST].translation = vec3_create(0.0f, 0.0f, 0.0f);
    pose_b->local_transforms[INDEX_FIRST].translation = vec3_create(10.0f, 0.0f, 0.0f);

    TEST_CHECK_OK(ctx, skeleton_pose_blend(pose_a, pose_b, 0.5f, pose_res));
    TEST_CHECK_FLOAT_NEAR(ctx, pose_res->local_transforms[INDEX_FIRST].translation.x, 5.0f, TEST_SKELETON_POSE_TOLERANCE);

    TEST_CHECK_RESULT(ctx, skeleton_pose_blend(NULL, pose_b, 0.5f, pose_res), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, skeleton_pose_blend(pose_a, NULL, 0.5f, pose_res), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, skeleton_pose_blend(pose_a, pose_b, 0.5f, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, skeleton_pose_blend(pose_a, pose_b, NAN, pose_res), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, skeleton_pose_create(NULL, 2U, &pose_res), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, skeleton_pose_create(ctx->allocator, 0U, &pose_res), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, skeleton_pose_create(ctx->allocator, 2U, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, skeleton_pose_destroy(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, skeleton_pose_destroy(pose_res));
    TEST_CHECK_OK(ctx, skeleton_pose_destroy(pose_b));
    TEST_CHECK_OK(ctx, skeleton_pose_destroy(pose_a));

    for (size_t fail_idx = SIZE_ZERO; fail_idx < 4U; fail_idx += SIZE_ONE) {
        FailingAllocator failer = {0};
        Allocator *failing = NULL;
        TEST_CHECK_OK(ctx, failing_allocator_init(&failer, ctx->allocator, fail_idx, true, &failing));
        TrackingAllocator tracker = {0};
        Allocator *tracked = NULL;
        TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, failing, &tracked));

        SkeletonPose *p = NULL;
        EngineResult res = skeleton_pose_create(tracked, TEST_SKELETON_POSE_JOINTS, &p);
        if (res == ENGINE_RESULT_OK) {
            TEST_CHECK_OK(ctx, skeleton_pose_destroy(p));
        }
        TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
    }
}

static void test_skeleton_pose_skinning_triangle(TestCaseContext *ctx)
{
    SkelJoint joints[TEST_SKELETON_POSE_JOINTS] = {0};
    SkelSocket sockets[TEST_SKELETON_POSE_SOCKETS] = {0};
    AssetSkeleton skel = {0};
    init_test_skeleton(&skel, joints, sockets);

    SkeletonPose *pose = NULL;
    TEST_CHECK_OK(ctx, skeleton_pose_create(ctx->allocator, TEST_SKELETON_POSE_JOINTS, &pose));

    pose->local_transforms[INDEX_FIRST].translation = vec3_create(2.0f, 0.0f, 0.0f);
    pose->local_transforms[U32_ONE].translation = vec3_create(0.0f, 2.0f, 0.0f);

    TEST_CHECK_OK(ctx, skeleton_pose_evaluate_globals(pose, &skel));
    TEST_CHECK_OK(ctx, skeleton_pose_evaluate_palette(pose, &skel));

    Vec3 orig_vertex = vec3_create(0.0f, 1.0f, 0.0f);
    float weight0 = 0.5f;
    float weight1 = 0.5f;

    Vec3 p0 = mat4_transform_vec3(pose->palette_matrices[INDEX_FIRST], orig_vertex);
    Vec3 p1 = mat4_transform_vec3(pose->palette_matrices[U32_ONE], orig_vertex);
    Vec3 skinned = vec3_add(vec3_scale(p0, weight0), vec3_scale(p1, weight1));

    TEST_CHECK_FLOAT_NEAR(ctx, skinned.x, 2.0f, TEST_SKELETON_POSE_TOLERANCE);
    TEST_CHECK_FLOAT_NEAR(ctx, skinned.y, 2.0f, TEST_SKELETON_POSE_TOLERANCE);

    TEST_CHECK_OK(ctx, skeleton_pose_destroy(pose));
}

static void test_real_bind(TestCaseContext *ctx)
{
    SkelJoint joints[TEST_SKELETON_POSE_JOINTS] = {0};
    SkelSocket sockets[TEST_SKELETON_POSE_SOCKETS] = {0};
    AssetSkeleton skeleton = {0};
    init_test_skeleton(&skeleton, joints, sockets);
    Mat4 root = mat4_from_trs(vec3_create(MATH_ONE_F32, MATH_TWO_F32, MATH_THREE_F32),
        quat_from_euler(MATH_HALF_F32, MATH_HALF_F32, MATH_HALF_F32), vec3_create(-MATH_ONE_F32, MATH_TWO_F32, MATH_ONE_F32));
    Mat4 child = mat4_mul(root, mat4_from_translation(vec3_create(MATH_ZERO_F32, MATH_ONE_F32, MATH_ZERO_F32)));
    TEST_CHECK_TRUE(ctx, mat4_inverse(root, &joints[INDEX_FIRST].inverse_bind_matrix));
    TEST_CHECK_TRUE(ctx, mat4_inverse(child, &joints[U32_ONE].inverse_bind_matrix));
    SkeletonPose *pose = NULL;
    TEST_CHECK_OK(ctx, skeleton_pose_create(ctx->allocator, skeleton.joint_count, &pose));
    TEST_CHECK_OK(ctx, skeleton_pose_reset_to_bind(pose, &skeleton));
    Mat4 identity = mat4_identity();
    for (uint32_t joint = U32_ZERO; joint < skeleton.joint_count; joint += U32_ONE) {
        for (size_t index = INDEX_FIRST; index < MAT4_SIZE; index += INDEX_STEP) {
            TEST_CHECK_FLOAT_NEAR(ctx, pose->palette_matrices[joint].m[index], identity.m[index], TEST_SKELETON_POSE_TOLERANCE);
        }
    }
    joints[U32_ONE].parent_index = (int32_t)U32_ONE;
    TEST_CHECK_RESULT(ctx, skeleton_pose_reset_to_bind(pose, &skeleton), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);
    joints[INDEX_FIRST].inverse_bind_matrix = mat4_zero();
    TEST_CHECK_RESULT(ctx, skeleton_pose_reset_to_bind(pose, &skeleton), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);
    TEST_CHECK_OK(ctx, skeleton_pose_destroy(pose));
}
static const TestCaseDesc SKELETON_POSE_CASES[] = {
    { TEST_SKELETON_POSE_CASE_NOMINAL, test_skeleton_pose_nominal_eval_and_leak },
    { TEST_SKELETON_POSE_CASE_BLEND, test_skeleton_pose_blend_and_guards },
    { TEST_SKELETON_POSE_CASE_SKINNING, test_skeleton_pose_skinning_triangle },
    { TEST_SKELETON_POSE_REAL_BIND, test_real_bind }
};

void test_skeleton_pose_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_SKELETON_POSE_SUITE;
    suite.cases = SKELETON_POSE_CASES;
    suite.case_count = sizeof(SKELETON_POSE_CASES) / sizeof(SKELETON_POSE_CASES[INDEX_FIRST]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
