#include "animation/test_clip_sampler.h"
#include <math.h>
#include "animation/clip_sampler.h"
#include "animation/test_clip_sampler_defs.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"

static void test_clip_sampler_interpolation(TestCaseContext *ctx)
{
    SkeletalKeyframe kfs[TEST_CLIP_SAMPLER_KEYFRAMES] = {0};
    kfs[INDEX_FIRST].time_seconds = 0.0f;
    kfs[INDEX_FIRST].position = vec3_create(0.0f, 0.0f, 0.0f);
    kfs[INDEX_FIRST].rotation = quat_identity();
    kfs[INDEX_FIRST].scale = vec3_create(1.0f, 1.0f, 1.0f);

    kfs[U32_ONE].time_seconds = 1.0f;
    kfs[U32_ONE].position = vec3_create(2.0f, 4.0f, 6.0f);
    kfs[U32_ONE].rotation = quat_identity();
    kfs[U32_ONE].scale = vec3_create(3.0f, 3.0f, 3.0f);

    SkeletalJointTrack track = {
        .joint_index = U32_ZERO,
        .keyframe_count = TEST_CLIP_SAMPLER_KEYFRAMES,
        .keyframes = kfs
    };

    JointTransform result = {0};
    TEST_CHECK_OK(ctx, clip_sampler_sample_track(&track, 0.5f, &result));
    TEST_CHECK_FLOAT_NEAR(ctx, result.translation.x, 1.0f, TEST_CLIP_SAMPLER_TOLERANCE);
    TEST_CHECK_FLOAT_NEAR(ctx, result.translation.y, 2.0f, TEST_CLIP_SAMPLER_TOLERANCE);
    TEST_CHECK_FLOAT_NEAR(ctx, result.translation.z, 3.0f, TEST_CLIP_SAMPLER_TOLERANCE);
    TEST_CHECK_FLOAT_NEAR(ctx, result.scale.x, 2.0f, TEST_CLIP_SAMPLER_TOLERANCE);
}

static void test_clip_sampler_bounds(TestCaseContext *ctx)
{
    SkeletalKeyframe kfs[TEST_CLIP_SAMPLER_KEYFRAMES] = {0};
    kfs[INDEX_FIRST].time_seconds = 0.0f;
    kfs[INDEX_FIRST].position = vec3_create(1.0f, 0.0f, 0.0f);
    kfs[INDEX_FIRST].rotation = quat_identity();
    kfs[INDEX_FIRST].scale = vec3_create(1.0f, 1.0f, 1.0f);

    kfs[U32_ONE].time_seconds = 2.0f;
    kfs[U32_ONE].position = vec3_create(5.0f, 0.0f, 0.0f);
    kfs[U32_ONE].rotation = quat_identity();
    kfs[U32_ONE].scale = vec3_create(1.0f, 1.0f, 1.0f);

    SkeletalJointTrack track = {
        .joint_index = U32_ZERO,
        .keyframe_count = TEST_CLIP_SAMPLER_KEYFRAMES,
        .keyframes = kfs
    };

    JointTransform result = {0};
    TEST_CHECK_OK(ctx, clip_sampler_sample_track(&track, -5.0f, &result));
    TEST_CHECK_FLOAT_NEAR(ctx, result.translation.x, 1.0f, TEST_CLIP_SAMPLER_TOLERANCE);

    TEST_CHECK_OK(ctx, clip_sampler_sample_track(&track, 10.0f, &result));
    TEST_CHECK_FLOAT_NEAR(ctx, result.translation.x, 5.0f, TEST_CLIP_SAMPLER_TOLERANCE);

    TEST_CHECK_RESULT(ctx, clip_sampler_sample_track(NULL, 1.0f, &result), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, clip_sampler_sample_track(&track, 1.0f, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, clip_sampler_sample_track(&track, NAN, &result), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    AssetSkeletalClip clip = {
        .duration_seconds = 2.0f,
        .track_count = U32_ONE,
        .tracks = &track
    };

    SkeletonPose *pose = NULL;
    TEST_CHECK_OK(ctx, skeleton_pose_create(ctx->allocator, U32_ONE, &pose));
    TEST_CHECK_OK(ctx, clip_sampler_sample_clip(&clip, 1.0f, pose));
    TEST_CHECK_FLOAT_NEAR(ctx, pose->local_transforms[INDEX_FIRST].translation.x, 3.0f, TEST_CLIP_SAMPLER_TOLERANCE);

    TEST_CHECK_RESULT(ctx, clip_sampler_sample_clip(NULL, 1.0f, pose), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, clip_sampler_sample_clip(&clip, 1.0f, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, clip_sampler_sample_clip(&clip, NAN, pose), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, skeleton_pose_destroy(pose));
}

static const TestCaseDesc CLIP_SAMPLER_CASES[] = {
    { TEST_CLIP_SAMPLER_CASE_INTERPOLATION, test_clip_sampler_interpolation },
    { TEST_CLIP_SAMPLER_CASE_BOUNDS, test_clip_sampler_bounds }
};

void test_clip_sampler_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_CLIP_SAMPLER_SUITE;
    suite.cases = CLIP_SAMPLER_CASES;
    suite.case_count = sizeof(CLIP_SAMPLER_CASES) / sizeof(CLIP_SAMPLER_CASES[INDEX_FIRST]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
