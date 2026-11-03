#include "animation/test_animation_player.h"
#include <string.h>
#include <math.h>
#include "animation/animation_player.h"
#include "animation/test_animation_player_defs.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"
#include "memory/failing_allocator.h"

static void init_single_joint_skeleton(AssetSkeleton *skel, SkelJoint *joint)
{
    joint->name[INDEX_FIRST] = 'r';
    joint->parent_index = SKELETON_NO_PARENT;
    joint->inverse_bind_matrix = mat4_identity();
    skel->joint_count = U32_ONE;
    skel->joints = joint;
    skel->socket_count = U32_ZERO;
    skel->sockets = NULL;
}

static void test_animation_player_play_and_markers(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    SkelJoint joint = {0};
    AssetSkeleton skel = {0};
    init_single_joint_skeleton(&skel, &joint);

    AnimationPlayer *player = NULL;
    TEST_CHECK_OK(ctx, animation_player_create(tracked, &skel, &player));
    TEST_CHECK_TRUE(ctx, player != NULL);

    SkeletalKeyframe kfs[2] = {0};
    kfs[0].time_seconds = 0.0f;
    kfs[0].position = vec3_zero();
    kfs[0].rotation = quat_identity();
    kfs[0].scale = vec3_one();
    kfs[1].time_seconds = 1.0f;
    kfs[1].position = vec3_create(10.0f, 0.0f, 0.0f);
    kfs[1].rotation = quat_identity();
    kfs[1].scale = vec3_one();

    SkeletalJointTrack track = {
        .joint_index = U32_ZERO,
        .keyframe_count = 2U,
        .keyframes = kfs
    };

    SkeletalMarker marker = {
        .name = "hit",
        .event_id = 99U,
        .time_seconds = 0.5f
    };

    AssetSkeletalClip clip = {
        .duration_seconds = 1.0f,
        .track_count = U32_ONE,
        .tracks = &track,
        .marker_count = U32_ONE,
        .markers = &marker
    };

    TEST_CHECK_OK(ctx, animation_player_play(player, &clip, false));

    ClipEventBuffer events = {0};
    TEST_CHECK_OK(ctx, animation_player_update_fixed_step(player, 0.3f, &events));
    TEST_CHECK_U32_EQ(ctx, events.count, U32_ZERO);

    TEST_CHECK_OK(ctx, animation_player_update_fixed_step(player, 0.3f, &events));
    TEST_CHECK_U32_EQ(ctx, events.count, U32_ONE);
    TEST_CHECK_U32_EQ(ctx, events.markers[INDEX_FIRST].event_id, 99U);

    const Mat4 *pal = NULL;
    uint32_t count = U32_ZERO;
    TEST_CHECK_OK(ctx, animation_player_get_palette(player, &pal, &count));
    TEST_CHECK_U32_EQ(ctx, count, U32_ONE);
    TEST_CHECK_FLOAT_NEAR(ctx, pal[INDEX_FIRST].m[12], 6.0f, TEST_ANIMATION_PLAYER_TOLERANCE);

    TEST_CHECK_OK(ctx, animation_player_destroy(player));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_animation_player_crossfade(TestCaseContext *ctx)
{
    SkelJoint joint = {0};
    AssetSkeleton skel = {0};
    init_single_joint_skeleton(&skel, &joint);

    AnimationPlayer *player = NULL;
    TEST_CHECK_OK(ctx, animation_player_create(ctx->allocator, &skel, &player));

    SkeletalKeyframe kfs_a[2] = {0};
    kfs_a[0].time_seconds = 0.0f;
    kfs_a[0].position = vec3_zero();
    kfs_a[0].rotation = quat_identity();
    kfs_a[0].scale = vec3_one();
    kfs_a[1].time_seconds = 1.0f;
    kfs_a[1].position = vec3_zero();
    kfs_a[1].rotation = quat_identity();
    kfs_a[1].scale = vec3_one();

    SkeletalJointTrack track_a = { .joint_index = U32_ZERO, .keyframe_count = 2U, .keyframes = kfs_a };
    AssetSkeletalClip clip_a = { .duration_seconds = 1.0f, .track_count = U32_ONE, .tracks = &track_a };

    SkeletalKeyframe kfs_b[2] = {0};
    kfs_b[0].time_seconds = 0.0f;
    kfs_b[0].position = vec3_create(10.0f, 0.0f, 0.0f);
    kfs_b[0].rotation = quat_identity();
    kfs_b[0].scale = vec3_one();
    kfs_b[1].time_seconds = 1.0f;
    kfs_b[1].position = vec3_create(10.0f, 0.0f, 0.0f);
    kfs_b[1].rotation = quat_identity();
    kfs_b[1].scale = vec3_one();

    SkeletalJointTrack track_b = { .joint_index = U32_ZERO, .keyframe_count = 2U, .keyframes = kfs_b };
    AssetSkeletalClip clip_b = { .duration_seconds = 1.0f, .track_count = U32_ONE, .tracks = &track_b };

    TEST_CHECK_OK(ctx, animation_player_play(player, &clip_a, true));
    TEST_CHECK_OK(ctx, animation_player_crossfade(player, &clip_b, 0.5f, true));
    TEST_CHECK_TRUE(ctx, player->is_blending);

    TEST_CHECK_OK(ctx, animation_player_update_fixed_step(player, 0.25f, NULL));
    TEST_CHECK_FLOAT_NEAR(ctx, player->blend_weight, 0.5f, TEST_ANIMATION_PLAYER_TOLERANCE);

    const SkeletonPose *p = animation_player_get_pose(player);
    TEST_CHECK_NOT_NULL(ctx, p);
    TEST_CHECK_FLOAT_NEAR(ctx, p->local_transforms[INDEX_FIRST].translation.x, 5.0f, TEST_ANIMATION_PLAYER_TOLERANCE);

    TEST_CHECK_OK(ctx, animation_player_update_fixed_step(player, 0.3f, NULL));
    TEST_CHECK_TRUE(ctx, !player->is_blending);
    TEST_CHECK_TRUE(ctx, player->current_clip == &clip_b);

    TEST_CHECK_OK(ctx, animation_player_destroy(player));
}

static void test_animation_player_seek_and_guards(TestCaseContext *ctx)
{
    SkelJoint joint = {0};
    AssetSkeleton skel = {0};
    init_single_joint_skeleton(&skel, &joint);

    AnimationPlayer *player = NULL;
    TEST_CHECK_OK(ctx, animation_player_create(ctx->allocator, &skel, &player));

    SkeletalKeyframe kfs[2] = {0};
    kfs[0].time_seconds = 0.0f;
    kfs[0].position = vec3_zero();
    kfs[0].rotation = quat_identity();
    kfs[0].scale = vec3_one();
    kfs[1].time_seconds = 1.0f;
    kfs[1].position = vec3_create(10.0f, 0.0f, 0.0f);
    kfs[1].rotation = quat_identity();
    kfs[1].scale = vec3_one();

    SkeletalJointTrack track = { .joint_index = U32_ZERO, .keyframe_count = 2U, .keyframes = kfs };
    AssetSkeletalClip clip = { .duration_seconds = 1.0f, .track_count = U32_ONE, .tracks = &track };

    TEST_CHECK_OK(ctx, animation_player_play(player, &clip, false));
    TEST_CHECK_OK(ctx, animation_player_seek(player, 0.8f));

    const SkeletonPose *p = animation_player_get_pose(player);
    TEST_CHECK_FLOAT_NEAR(ctx, p->local_transforms[INDEX_FIRST].translation.x, 8.0f, TEST_ANIMATION_PLAYER_TOLERANCE);

    TEST_CHECK_RESULT(ctx, animation_player_create(NULL, &skel, &player), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, animation_player_create(ctx->allocator, NULL, &player), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, animation_player_destroy(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, animation_player_seek(player, NAN), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, animation_player_destroy(player));

    for (size_t fail_idx = SIZE_ZERO; fail_idx < 5U; fail_idx += SIZE_ONE) {
        FailingAllocator failer = {0};
        Allocator *failing = NULL;
        TEST_CHECK_OK(ctx, failing_allocator_init(&failer, ctx->allocator, fail_idx, true, &failing));
        TrackingAllocator tracker = {0};
        Allocator *tracked = NULL;
        TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, failing, &tracked));

        AnimationPlayer *pl = NULL;
        EngineResult res = animation_player_create(tracked, &skel, &pl);
        if (res == ENGINE_RESULT_OK) {
            TEST_CHECK_OK(ctx, animation_player_destroy(pl));
        }
        TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
    }
}

static const TestCaseDesc ANIMATION_PLAYER_CASES[] = {
    { TEST_ANIMATION_PLAYER_CASE_PLAY, test_animation_player_play_and_markers },
    { TEST_ANIMATION_PLAYER_CASE_CROSSFADE, test_animation_player_crossfade },
    { TEST_ANIMATION_PLAYER_CASE_SEEK, test_animation_player_seek_and_guards }
};

void test_animation_player_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_ANIMATION_PLAYER_SUITE;
    suite.cases = ANIMATION_PLAYER_CASES;
    suite.case_count = sizeof(ANIMATION_PLAYER_CASES) / sizeof(ANIMATION_PLAYER_CASES[INDEX_FIRST]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
