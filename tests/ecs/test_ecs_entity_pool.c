#include "ecs/test_ecs_entity_pool.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "ecs/ecs_entity_pool.h"
#include "ecs/test_ecs_entity_pool_defs.h"

static void test_spawn_and_recycle(TestCaseContext *ctx)
{
    EcsEntityPool pool;
    EngineResult res = ecs_entity_pool_init(&pool, ctx->allocator, TEST_POOL_INITIAL_CAP);
    TEST_CHECK_OK(ctx, res);

    EntityId e1 = {0};
    res = ecs_entity_pool_spawn(&pool, &e1);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, entity_id_is_valid(e1));
    TEST_CHECK_TRUE(ctx, ecs_entity_pool_is_alive(&pool, e1));

    EntityId e2 = {0};
    res = ecs_entity_pool_spawn(&pool, &e2);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, !entity_id_equal(e1, e2));
    TEST_CHECK_TRUE(ctx, ecs_entity_pool_is_alive(&pool, e2));

    res = ecs_entity_pool_despawn(&pool, e1);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, !ecs_entity_pool_is_alive(&pool, e1));
    TEST_CHECK_TRUE(ctx, ecs_entity_pool_is_alive(&pool, e2));

    EntityId e1_recycled = {0};
    res = ecs_entity_pool_spawn(&pool, &e1_recycled);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_U32_EQ(ctx, e1_recycled.index, e1.index);
    TEST_CHECK_TRUE(ctx, e1_recycled.generation > e1.generation);
    TEST_CHECK_TRUE(ctx, !ecs_entity_pool_is_alive(&pool, e1));
    TEST_CHECK_TRUE(ctx, ecs_entity_pool_is_alive(&pool, e1_recycled));

    res = ecs_entity_pool_despawn(&pool, e1);
    TEST_CHECK_RESULT(ctx, res, ENGINE_RESULT_ERR_STALE_HANDLE);

    ecs_entity_pool_cleanup(&pool);
}

static void test_growth_and_invalid_args(TestCaseContext *ctx)
{
    EcsEntityPool pool;
    EngineResult res = ecs_entity_pool_init(&pool, ctx->allocator, TEST_POOL_INITIAL_CAP);
    TEST_CHECK_OK(ctx, res);

    EntityId entities[TEST_POOL_SPAWN_COUNT];
    for (size_t i = INDEX_FIRST; i < TEST_POOL_SPAWN_COUNT; i += INDEX_STEP) {
        res = ecs_entity_pool_spawn(&pool, &entities[i]);
        TEST_CHECK_OK(ctx, res);
        TEST_CHECK_TRUE(ctx, ecs_entity_pool_is_alive(&pool, entities[i]));
    }

    TEST_CHECK_TRUE(ctx, ecs_entity_pool_capacity(&pool) >= TEST_POOL_SPAWN_COUNT);
    TEST_CHECK_SIZE_EQ(ctx, ecs_entity_pool_active_count(&pool), TEST_POOL_SPAWN_COUNT);

    for (size_t i = INDEX_FIRST; i < TEST_POOL_SPAWN_COUNT; i += INDEX_STEP) {
        TEST_CHECK_TRUE(ctx, ecs_entity_pool_is_alive(&pool, entities[i]));
    }

    TEST_CHECK_RESULT(ctx, ecs_entity_pool_init(NULL, ctx->allocator, TEST_POOL_INITIAL_CAP), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, ecs_entity_pool_spawn(NULL, &entities[INDEX_FIRST]), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, ecs_entity_pool_despawn(NULL, entities[INDEX_FIRST]), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    ecs_entity_pool_cleanup(&pool);
}

static const TestCaseDesc k_pool_cases[] = {
    {TEST_CASE_ENTITY_POOL_SPAWN_RECYCLE, test_spawn_and_recycle},
    {TEST_CASE_ENTITY_POOL_GROWTH_OOM, test_growth_and_invalid_args}};

void test_ecs_entity_pool_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_ECS_ENTITY_POOL_SUITE_NAME;
    suite.cases = k_pool_cases;
    suite.case_count = sizeof(k_pool_cases) / sizeof(k_pool_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
