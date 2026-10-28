#include "ecs/test_ecs_query.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "ecs/ecs_world.h"
#include "ecs/ecs_query.h"
#include "ecs/test_ecs_query_defs.h"

static void test_multi_include_query(TestCaseContext *ctx)
{
    EcsWorld world;
    EngineResult res = ecs_world_init(&world, ctx->allocator, TEST_QUERY_WORLD_CAP);
    TEST_CHECK_OK(ctx, res);

    ComponentDescriptor pos_desc = {"Pos", sizeof(QueryTestPosition), _Alignof(QueryTestPosition)};
    ComponentDescriptor vel_desc = {"Vel", sizeof(QueryTestVelocity), _Alignof(QueryTestVelocity)};

    ComponentTypeId pos_type = 0;
    ComponentTypeId vel_type = 0;
    res = ecs_world_register_component(&world, &pos_desc, &pos_type);
    TEST_CHECK_OK(ctx, res);
    res = ecs_world_register_component(&world, &vel_desc, &vel_type);
    TEST_CHECK_OK(ctx, res);

    EntityId e1 = {0};
    EntityId e2 = {0};
    EntityId e3 = {0};
    res = ecs_world_spawn(&world, &e1);
    TEST_CHECK_OK(ctx, res);
    res = ecs_world_spawn(&world, &e2);
    TEST_CHECK_OK(ctx, res);
    res = ecs_world_spawn(&world, &e3);
    TEST_CHECK_OK(ctx, res);

    QueryTestPosition pos_val = {TEST_QUERY_POS_X, TEST_QUERY_POS_Y};
    QueryTestVelocity vel_val = {TEST_QUERY_VEL_X, TEST_QUERY_VEL_Y};

    res = ecs_world_attach(&world, e1, pos_type, &pos_val);
    TEST_CHECK_OK(ctx, res);
    res = ecs_world_attach(&world, e1, vel_type, &vel_val);
    TEST_CHECK_OK(ctx, res);

    res = ecs_world_attach(&world, e2, pos_type, &pos_val);
    TEST_CHECK_OK(ctx, res);

    res = ecs_world_attach(&world, e3, pos_type, &pos_val);
    TEST_CHECK_OK(ctx, res);
    res = ecs_world_attach(&world, e3, vel_type, &vel_val);
    TEST_CHECK_OK(ctx, res);

    ComponentTypeId includes[] = {pos_type, vel_type};
    EcsQuery query;
    res = ecs_query_init(&query, &world, includes, TEST_QUERY_COUNT_TWO, NULL, TEST_QUERY_COUNT_ZERO);
    TEST_CHECK_OK(ctx, res);

    size_t matched_count = TEST_QUERY_COUNT_ZERO;
    EntityId matched = {0};
    while (ecs_query_next(&query, &matched)) {
        matched_count += TEST_QUERY_COUNT_ONE;
        TEST_CHECK_TRUE(ctx, entity_id_equal(matched, e1) || entity_id_equal(matched, e3));
        TEST_CHECK_TRUE(ctx, !entity_id_equal(matched, e2));
    }
    TEST_CHECK_SIZE_EQ(ctx, matched_count, TEST_QUERY_COUNT_TWO);

    ecs_world_cleanup(&world);
}

static void test_exclude_and_driver_selection(TestCaseContext *ctx)
{
    EcsWorld world;
    EngineResult res = ecs_world_init(&world, ctx->allocator, TEST_QUERY_WORLD_CAP);
    TEST_CHECK_OK(ctx, res);

    ComponentDescriptor pos_desc = {"Pos", sizeof(QueryTestPosition), _Alignof(QueryTestPosition)};
    ComponentDescriptor dead_desc = {"DeadTag", ECS_COUNT_ZERO, ECS_COUNT_ZERO};

    ComponentTypeId pos_type = 0;
    ComponentTypeId dead_type = 0;
    res = ecs_world_register_component(&world, &pos_desc, &pos_type);
    TEST_CHECK_OK(ctx, res);
    res = ecs_world_register_component(&world, &dead_desc, &dead_type);
    TEST_CHECK_OK(ctx, res);

    EntityId e1 = {0};
    EntityId e2 = {0};
    res = ecs_world_spawn(&world, &e1);
    TEST_CHECK_OK(ctx, res);
    res = ecs_world_spawn(&world, &e2);
    TEST_CHECK_OK(ctx, res);

    QueryTestPosition pos_val = {TEST_QUERY_POS2_X, TEST_QUERY_POS2_Y};
    res = ecs_world_attach(&world, e1, pos_type, &pos_val);
    TEST_CHECK_OK(ctx, res);

    res = ecs_world_attach(&world, e2, pos_type, &pos_val);
    TEST_CHECK_OK(ctx, res);
    res = ecs_world_attach(&world, e2, dead_type, NULL);
    TEST_CHECK_OK(ctx, res);

    ComponentTypeId includes[] = {pos_type};
    ComponentTypeId excludes[] = {dead_type};
    EcsQuery query;
    res = ecs_query_init(&query, &world, includes, TEST_QUERY_COUNT_ONE, excludes, TEST_QUERY_COUNT_ONE);
    TEST_CHECK_OK(ctx, res);

    size_t matched_count = TEST_QUERY_COUNT_ZERO;
    EntityId matched = {0};
    while (ecs_query_next(&query, &matched)) {
        matched_count += TEST_QUERY_COUNT_ONE;
        TEST_CHECK_TRUE(ctx, entity_id_equal(matched, e1));
    }
    TEST_CHECK_SIZE_EQ(ctx, matched_count, TEST_QUERY_COUNT_ONE);

    ecs_world_cleanup(&world);
}

static const TestCaseDesc k_query_cases[] = {
    {TEST_CASE_QUERY_MULTI_INCLUDE, test_multi_include_query},
    {TEST_CASE_QUERY_EXCLUDE_AND_DRIVER, test_exclude_and_driver_selection}};

void test_ecs_query_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_ECS_QUERY_SUITE_NAME;
    suite.cases = k_query_cases;
    suite.case_count = sizeof(k_query_cases) / sizeof(k_query_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
