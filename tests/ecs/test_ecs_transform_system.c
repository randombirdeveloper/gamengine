#include "ecs/test_ecs_transform_system.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "ecs/ecs_transform_system.h"
#include "ecs/test_ecs_transform_system_defs.h"
#include "math/transform3d.h"
#include "math/vec3.h"

static void test_ecs_transform_system_guards_fn(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, ecs_transform_system_update(NULL, TEST_ECS_TYPE_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_ecs_transform_system_update_fn(TestCaseContext *ctx)
{
    EcsWorld world;
    TEST_CHECK_OK(ctx, ecs_world_init(&world, ctx->allocator, TEST_ECS_TF_CAPACITY));

    ComponentDescriptor desc = {
        .name = TEST_ECS_TF_NAME,
        .size = sizeof(Transform3D),
        .alignment = _Alignof(Transform3D)
    };
    ComponentTypeId tf_type = TEST_ECS_TYPE_ZERO;
    TEST_CHECK_OK(ctx, ecs_world_register_component(&world, &desc, &tf_type));

    EntityId ent;
    TEST_CHECK_OK(ctx, ecs_world_spawn(&world, &ent));

    Transform3D tf = transform3d_identity();
    tf.position = vec3_create(TEST_ECS_TF_POS_X, TEST_ECS_TF_POS_Y, TEST_ECS_TF_POS_Z);
    TEST_CHECK_OK(ctx, ecs_world_attach(&world, ent, tf_type, &tf));

    TEST_CHECK_OK(ctx, ecs_transform_system_update(&world, tf_type));

    const Transform3D *res_tf = (const Transform3D *)ecs_world_get(&world, ent, tf_type);
    TEST_CHECK_NOT_NULL(ctx, res_tf);
    TEST_CHECK_FLOAT_NEAR(ctx, res_tf->position.x, TEST_ECS_TF_POS_X, TEST_ECS_TF_TOLERANCE);
    TEST_CHECK_FLOAT_NEAR(ctx, res_tf->position.y, TEST_ECS_TF_POS_Y, TEST_ECS_TF_TOLERANCE);
    TEST_CHECK_FLOAT_NEAR(ctx, res_tf->position.z, TEST_ECS_TF_POS_Z, TEST_ECS_TF_TOLERANCE);

    ecs_world_cleanup(&world);
}

static const TestCaseDesc TRANSFORM_SYSTEM_CASES[] = {
    { TEST_ECS_TRANSFORM_CASE_GUARDS, test_ecs_transform_system_guards_fn },
    { TEST_ECS_TRANSFORM_CASE_UPDATE, test_ecs_transform_system_update_fn }
};

void test_ecs_transform_system_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_ECS_TRANSFORM_SUITE_NAME;
    suite.cases = TRANSFORM_SYSTEM_CASES;
    suite.case_count = sizeof(TRANSFORM_SYSTEM_CASES) / sizeof(TRANSFORM_SYSTEM_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
