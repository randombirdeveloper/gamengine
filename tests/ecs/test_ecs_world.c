#include "ecs/test_ecs_world.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "ecs/ecs_world.h"
#include "ecs/test_ecs_world_defs.h"

static void test_world_spawn_and_attach(TestCaseContext *ctx)
{
    EcsWorld world;
    EngineResult res = ecs_world_init(&world, ctx->allocator, TEST_WORLD_INITIAL_CAP);
    TEST_CHECK_OK(ctx, res);

    ComponentDescriptor pos_desc = {"Position", sizeof(TestPos), _Alignof(TestPos)};
    ComponentTypeId pos_type = 0;
    res = ecs_world_register_component(&world, &pos_desc, &pos_type);
    TEST_CHECK_OK(ctx, res);

    ComponentDescriptor vel_desc = {"Velocity", sizeof(TestVel), _Alignof(TestVel)};
    ComponentTypeId vel_type = 0;
    res = ecs_world_register_component(&world, &vel_desc, &vel_type);
    TEST_CHECK_OK(ctx, res);

    EntityId e = {0};
    res = ecs_world_spawn(&world, &e);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, ecs_world_is_alive(&world, e));

    TestPos pos = {TEST_POS_X, TEST_POS_Y, TEST_POS_Z};
    res = ecs_world_attach(&world, e, pos_type, &pos);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, ecs_world_has(&world, e, pos_type));
    TEST_CHECK_TRUE(ctx, !ecs_world_has(&world, e, vel_type));

    const TestPos *retrieved_pos = (const TestPos *)ecs_world_get(&world, e, pos_type);
    TEST_CHECK_NOT_NULL(ctx, retrieved_pos);
    TEST_CHECK_FLOAT_NEAR(ctx, retrieved_pos->x, TEST_POS_X, TEST_WORLD_TOLERANCE);
    TEST_CHECK_FLOAT_NEAR(ctx, retrieved_pos->y, TEST_POS_Y, TEST_WORLD_TOLERANCE);
    TEST_CHECK_FLOAT_NEAR(ctx, retrieved_pos->z, TEST_POS_Z, TEST_WORLD_TOLERANCE);

    TestVel vel = {TEST_VEL_X, TEST_VEL_Y, TEST_VEL_Z};
    res = ecs_world_attach(&world, e, vel_type, &vel);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, ecs_world_has(&world, e, vel_type));

    res = ecs_world_detach(&world, e, pos_type);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, !ecs_world_has(&world, e, pos_type));
    TEST_CHECK_TRUE(ctx, ecs_world_has(&world, e, vel_type));

    ecs_world_cleanup(&world);
}

static void test_world_despawn_and_cleanup(TestCaseContext *ctx)
{
    EcsWorld world;
    EngineResult res = ecs_world_init(&world, ctx->allocator, TEST_WORLD_INITIAL_CAP);
    TEST_CHECK_OK(ctx, res);

    ComponentDescriptor tag_desc = {"Tag", ECS_COUNT_ZERO, ECS_COUNT_ZERO};
    ComponentTypeId tag_type = 0;
    res = ecs_world_register_component(&world, &tag_desc, &tag_type);
    TEST_CHECK_OK(ctx, res);

    EntityId e1 = {0};
    EntityId e2 = {0};
    res = ecs_world_spawn(&world, &e1);
    TEST_CHECK_OK(ctx, res);
    res = ecs_world_spawn(&world, &e2);
    TEST_CHECK_OK(ctx, res);

    res = ecs_world_attach(&world, e1, tag_type, NULL);
    TEST_CHECK_OK(ctx, res);
    res = ecs_world_attach(&world, e2, tag_type, NULL);
    TEST_CHECK_OK(ctx, res);

    const EcsSparseSet *set = ecs_world_get_sparse_set(&world, tag_type);
    TEST_CHECK_NOT_NULL(ctx, set);
    TEST_CHECK_SIZE_EQ(ctx, ecs_sparse_set_dense_count(set), TEST_WORLD_COUNT_TWO);

    res = ecs_world_despawn(&world, e1);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, !ecs_world_is_alive(&world, e1));
    TEST_CHECK_TRUE(ctx, ecs_world_is_alive(&world, e2));
    TEST_CHECK_SIZE_EQ(ctx, ecs_sparse_set_dense_count(set), TEST_WORLD_COUNT_ONE);
    TEST_CHECK_TRUE(ctx, ecs_world_has(&world, e2, tag_type));

    EntityId dead_entity = e1;
    res = ecs_world_attach(&world, dead_entity, tag_type, NULL);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_STALE_HANDLE);

    ecs_world_cleanup(&world);
}

static const TestCaseDesc k_world_cases[] = {
    {TEST_CASE_WORLD_SPAWN_ATTACH, test_world_spawn_and_attach},
    {TEST_CASE_WORLD_DESPAWN_CLEANUP, test_world_despawn_and_cleanup}};

void test_ecs_world_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_ECS_WORLD_SUITE_NAME;
    suite.cases = k_world_cases;
    suite.case_count = sizeof(k_world_cases) / sizeof(k_world_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
