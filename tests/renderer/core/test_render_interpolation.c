#include "renderer/core/test_render_interpolation.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "math/quat.h"
#include "math/vec3.h"
#include "memory/failing_allocator.h"
#include "renderer/core/render_interpolation.h"
#include "renderer/core/test_render_interpolation_defs.h"

static void test_render_interpolation_lifecycle_fn(TestCaseContext *ctx)
{
    RenderInterpolation interp;
    TEST_CHECK_OK(ctx, render_interpolation_init(&interp, ctx->allocator, TEST_RENDER_INTERPOLATION_CAP_INITIAL));
    TEST_CHECK_TRUE(ctx, render_interpolation_capacity(&interp) >= TEST_RENDER_INTERPOLATION_CAP_INITIAL);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)render_interpolation_active_count(&interp), TEST_RENDER_INTERPOLATION_U32_ZERO);
    TEST_CHECK_OK(ctx, render_interpolation_reset(&interp));
    render_interpolation_cleanup(&interp);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)render_interpolation_capacity(&interp), TEST_RENDER_INTERPOLATION_U32_ZERO);
}

static void test_render_interpolation_pre_post_fn(TestCaseContext *ctx)
{
    EcsWorld world;
    TEST_CHECK_OK(ctx, ecs_world_init(&world, ctx->allocator, TEST_RENDER_INTERPOLATION_ECS_CAPACITY));

    ComponentDescriptor tf_desc = {
        .name = TEST_RENDER_INTERPOLATION_TF_NAME,
        .size = sizeof(Transform3D),
        .alignment = _Alignof(Transform3D)
    };
    ComponentTypeId tf_type = TEST_RENDER_INTERPOLATION_TYPE_ZERO;
    TEST_CHECK_OK(ctx, ecs_world_register_component(&world, &tf_desc, &tf_type));

    EntityId ent = {0};
    TEST_CHECK_OK(ctx, ecs_world_spawn(&world, &ent));

    Transform3D tf1 = {
        .position = vec3_create(TEST_RENDER_INTERPOLATION_POS1_X, TEST_RENDER_INTERPOLATION_POS1_Y, TEST_RENDER_INTERPOLATION_POS1_Z),
        .rotation = quat_identity(),
        .scale = vec3_create(TEST_RENDER_INTERPOLATION_F32_ONE, TEST_RENDER_INTERPOLATION_F32_ONE, TEST_RENDER_INTERPOLATION_F32_ONE)
    };
    TEST_CHECK_OK(ctx, ecs_world_attach(&world, ent, tf_type, &tf1));

    RenderInterpolation interp;
    TEST_CHECK_OK(ctx, render_interpolation_init(&interp, ctx->allocator, TEST_RENDER_INTERPOLATION_CAP_INITIAL));

    TEST_CHECK_OK(ctx, render_interpolation_pre_step(&interp, &world, tf_type));
    TEST_CHECK_TRUE(ctx, render_interpolation_has_entity(&interp, ent));

    Transform3D *mut_tf = (Transform3D *)ecs_world_get_mut(&world, ent, tf_type);
    TEST_CHECK_NOT_NULL(ctx, mut_tf);
    mut_tf->position = vec3_create(TEST_RENDER_INTERPOLATION_POS2_X, TEST_RENDER_INTERPOLATION_POS2_Y, TEST_RENDER_INTERPOLATION_POS2_Z);

    TEST_CHECK_OK(ctx, render_interpolation_post_step(&interp, &world, tf_type));

    Transform3D eval_pose = {0};
    TEST_CHECK_OK(ctx, render_interpolation_evaluate(&interp, ent, NULL, TEST_RENDER_INTERPOLATION_F32_ZERO, &eval_pose));
    TEST_CHECK_TRUE(ctx, vec3_distance(eval_pose.position, tf1.position) < TEST_RENDER_INTERPOLATION_TOLERANCE);

    TEST_CHECK_OK(ctx, render_interpolation_evaluate(&interp, ent, NULL, TEST_RENDER_INTERPOLATION_F32_HALF, &eval_pose));
    Vec3 expected_half = vec3_create(TEST_RENDER_INTERPOLATION_POS_HALF_X, TEST_RENDER_INTERPOLATION_POS_HALF_Y, TEST_RENDER_INTERPOLATION_POS_HALF_Z);
    TEST_CHECK_TRUE(ctx, vec3_distance(eval_pose.position, expected_half) < TEST_RENDER_INTERPOLATION_TOLERANCE);

    TEST_CHECK_OK(ctx, render_interpolation_evaluate(&interp, ent, NULL, TEST_RENDER_INTERPOLATION_F32_ONE, &eval_pose));
    TEST_CHECK_TRUE(ctx, vec3_distance(eval_pose.position, mut_tf->position) < TEST_RENDER_INTERPOLATION_TOLERANCE);

    render_interpolation_cleanup(&interp);
    ecs_world_cleanup(&world);
}

static void test_render_interpolation_spawn_despawn_fn(TestCaseContext *ctx)
{
    EcsWorld world;
    TEST_CHECK_OK(ctx, ecs_world_init(&world, ctx->allocator, TEST_RENDER_INTERPOLATION_ECS_CAPACITY));

    ComponentDescriptor tf_desc = {
        .name = TEST_RENDER_INTERPOLATION_TF_NAME,
        .size = sizeof(Transform3D),
        .alignment = _Alignof(Transform3D)
    };
    ComponentTypeId tf_type = TEST_RENDER_INTERPOLATION_TYPE_ZERO;
    TEST_CHECK_OK(ctx, ecs_world_register_component(&world, &tf_desc, &tf_type));

    RenderInterpolation interp;
    TEST_CHECK_OK(ctx, render_interpolation_init(&interp, ctx->allocator, TEST_RENDER_INTERPOLATION_CAP_INITIAL));

    EntityId ent = {0};
    TEST_CHECK_OK(ctx, ecs_world_spawn(&world, &ent));
    Transform3D tf = {
        .position = vec3_create(TEST_RENDER_INTERPOLATION_POS2_X, TEST_RENDER_INTERPOLATION_POS2_Y, TEST_RENDER_INTERPOLATION_POS2_Z),
        .rotation = quat_identity(),
        .scale = vec3_create(TEST_RENDER_INTERPOLATION_F32_ONE, TEST_RENDER_INTERPOLATION_F32_ONE, TEST_RENDER_INTERPOLATION_F32_ONE)
    };
    TEST_CHECK_OK(ctx, ecs_world_attach(&world, ent, tf_type, &tf));

    TEST_CHECK_OK(ctx, render_interpolation_post_step(&interp, &world, tf_type));

    Transform3D eval_pose = {0};
    TEST_CHECK_OK(ctx, render_interpolation_evaluate(&interp, ent, NULL, TEST_RENDER_INTERPOLATION_F32_HALF, &eval_pose));
    TEST_CHECK_TRUE(ctx, vec3_distance(eval_pose.position, tf.position) < TEST_RENDER_INTERPOLATION_TOLERANCE);

    TEST_CHECK_OK(ctx, ecs_world_despawn(&world, ent));
    TEST_CHECK_OK(ctx, render_interpolation_post_step(&interp, &world, tf_type));
    TEST_CHECK_FALSE(ctx, render_interpolation_has_entity(&interp, ent));

    render_interpolation_cleanup(&interp);
    ecs_world_cleanup(&world);
}

static void test_render_interpolation_snap_fallback_fn(TestCaseContext *ctx)
{
    RenderInterpolation interp;
    TEST_CHECK_OK(ctx, render_interpolation_init(&interp, ctx->allocator, TEST_RENDER_INTERPOLATION_CAP_INITIAL));

    EntityId ent = { .index = 3U, .generation = 1U };
    Transform3D snap_tf = {
        .position = vec3_create(TEST_RENDER_INTERPOLATION_SNAP_X, TEST_RENDER_INTERPOLATION_SNAP_Y, TEST_RENDER_INTERPOLATION_SNAP_Z),
        .rotation = quat_identity(),
        .scale = vec3_create(TEST_RENDER_INTERPOLATION_F32_ONE, TEST_RENDER_INTERPOLATION_F32_ONE, TEST_RENDER_INTERPOLATION_F32_ONE)
    };
    TEST_CHECK_OK(ctx, render_interpolation_snap_entity(&interp, ent, &snap_tf));

    Transform3D eval_pose = {0};
    TEST_CHECK_OK(ctx, render_interpolation_evaluate(&interp, ent, NULL, TEST_RENDER_INTERPOLATION_F32_HALF, &eval_pose));
    TEST_CHECK_TRUE(ctx, vec3_distance(eval_pose.position, snap_tf.position) < TEST_RENDER_INTERPOLATION_TOLERANCE);

    EntityId missing_ent = { .index = 99U, .generation = 5U };
    Transform3D fallback_tf = {
        .position = vec3_create(TEST_RENDER_INTERPOLATION_POS2_X, TEST_RENDER_INTERPOLATION_POS2_Y, TEST_RENDER_INTERPOLATION_POS2_Z),
        .rotation = quat_identity(),
        .scale = vec3_create(TEST_RENDER_INTERPOLATION_F32_ONE, TEST_RENDER_INTERPOLATION_F32_ONE, TEST_RENDER_INTERPOLATION_F32_ONE)
    };
    TEST_CHECK_OK(ctx, render_interpolation_evaluate(&interp, missing_ent, &fallback_tf, TEST_RENDER_INTERPOLATION_F32_HALF, &eval_pose));
    TEST_CHECK_TRUE(ctx, vec3_distance(eval_pose.position, fallback_tf.position) < TEST_RENDER_INTERPOLATION_TOLERANCE);

    render_interpolation_cleanup(&interp);
}

static void test_render_interpolation_guards_oom_fn(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, render_interpolation_init(NULL, ctx->allocator, TEST_RENDER_INTERPOLATION_CAP_INITIAL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, render_interpolation_init((RenderInterpolation *)ctx, NULL, TEST_RENDER_INTERPOLATION_CAP_INITIAL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, render_interpolation_reset(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, render_interpolation_pre_step(NULL, NULL, TEST_RENDER_INTERPOLATION_TYPE_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, render_interpolation_post_step(NULL, NULL, TEST_RENDER_INTERPOLATION_TYPE_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, render_interpolation_snap_entity(NULL, (EntityId){0}, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, render_interpolation_evaluate(NULL, (EntityId){0}, NULL, TEST_RENDER_INTERPOLATION_F32_ZERO, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    FailingAllocator failer;
    Allocator *fail_alloc = NULL;
    TEST_CHECK_OK(ctx, failing_allocator_init(&failer, ctx->allocator, 1U, false, &fail_alloc));
    RenderInterpolation interp;
    TEST_CHECK_RESULT(ctx, render_interpolation_init(&interp, fail_alloc, TEST_RENDER_INTERPOLATION_CAP_INITIAL), ENGINE_RESULT_ERR_OUT_OF_MEMORY);
}

static const TestCaseDesc TEST_CASES[] = {
    { TEST_RENDER_INTERPOLATION_CASE_LIFECYCLE, test_render_interpolation_lifecycle_fn },
    { TEST_RENDER_INTERPOLATION_CASE_PRE_POST, test_render_interpolation_pre_post_fn },
    { TEST_RENDER_INTERPOLATION_CASE_SPAWN_DESPAWN, test_render_interpolation_spawn_despawn_fn },
    { TEST_RENDER_INTERPOLATION_CASE_SNAP_FALLBACK, test_render_interpolation_snap_fallback_fn },
    { TEST_RENDER_INTERPOLATION_CASE_GUARDS_OOM, test_render_interpolation_guards_oom_fn }
};

void test_render_interpolation_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_RENDER_INTERPOLATION_SUITE;
    suite.cases = TEST_CASES;
    suite.case_count = sizeof(TEST_CASES) / sizeof(TEST_CASES[0]);
    test_runner_register_suite(runner, &suite);
}
