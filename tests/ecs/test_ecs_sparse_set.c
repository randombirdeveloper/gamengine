#include "ecs/test_ecs_sparse_set.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "ecs/ecs_sparse_set.h"
#include "ecs/test_ecs_sparse_set_defs.h"

static void test_add_get_and_swap_remove(TestCaseContext *ctx)
{
    EcsSparseSet set;
    EngineResult res = ecs_sparse_set_init(
        &set,
        ctx->allocator,
        sizeof(int),
        _Alignof(int),
        TEST_SPARSE_SET_INITIAL_CAP);
    TEST_CHECK_OK(ctx, res);

    EntityId e1 = {0, 1};
    EntityId e2 = {1, 1};
    EntityId e3 = {2, 1};

    int val1 = TEST_SPARSE_VAL_A;
    int val2 = TEST_SPARSE_VAL_B;
    int val3 = TEST_SPARSE_VAL_C;

    res = ecs_sparse_set_add(&set, e1, &val1);
    TEST_CHECK_OK(ctx, res);
    res = ecs_sparse_set_add(&set, e2, &val2);
    TEST_CHECK_OK(ctx, res);
    res = ecs_sparse_set_add(&set, e3, &val3);
    TEST_CHECK_OK(ctx, res);

    TEST_CHECK_SIZE_EQ(ctx, ecs_sparse_set_dense_count(&set), TEST_SPARSE_COUNT_THREE);
    TEST_CHECK_TRUE(ctx, ecs_sparse_set_has(&set, e1));
    TEST_CHECK_TRUE(ctx, ecs_sparse_set_has(&set, e2));
    TEST_CHECK_TRUE(ctx, ecs_sparse_set_has(&set, e3));

    const int *read1 = (const int *)ecs_sparse_set_get(&set, e1);
    TEST_CHECK_NOT_NULL(ctx, read1);
    TEST_CHECK_I64_EQ(ctx, *read1, TEST_SPARSE_VAL_A);

    res = ecs_sparse_set_remove(&set, e2);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_SIZE_EQ(ctx, ecs_sparse_set_dense_count(&set), TEST_SPARSE_COUNT_TWO);
    TEST_CHECK_TRUE(ctx, !ecs_sparse_set_has(&set, e2));
    TEST_CHECK_TRUE(ctx, ecs_sparse_set_has(&set, e1));
    TEST_CHECK_TRUE(ctx, ecs_sparse_set_has(&set, e3));

    const int *read3 = (const int *)ecs_sparse_set_get(&set, e3);
    TEST_CHECK_NOT_NULL(ctx, read3);
    TEST_CHECK_I64_EQ(ctx, *read3, TEST_SPARSE_VAL_C);

    ecs_sparse_set_cleanup(&set);
}

static void test_paging_and_tag_components(TestCaseContext *ctx)
{
    EcsSparseSet tag_set;
    EngineResult res = ecs_sparse_set_init(
        &tag_set,
        ctx->allocator,
        ECS_COUNT_ZERO,
        ECS_COUNT_ZERO,
        TEST_SPARSE_SET_INITIAL_CAP);
    TEST_CHECK_OK(ctx, res);

    EntityId e_large1 = {TEST_SPARSE_LARGE_INDEX_A, 1};
    EntityId e_large2 = {TEST_SPARSE_LARGE_INDEX_B, 1};

    res = ecs_sparse_set_add(&tag_set, e_large1, NULL);
    TEST_CHECK_OK(ctx, res);
    res = ecs_sparse_set_add(&tag_set, e_large2, NULL);
    TEST_CHECK_OK(ctx, res);

    TEST_CHECK_TRUE(ctx, ecs_sparse_set_has(&tag_set, e_large1));
    TEST_CHECK_TRUE(ctx, ecs_sparse_set_has(&tag_set, e_large2));

    EntityId e_fake = {TEST_SPARSE_LARGE_INDEX_A, 2};
    TEST_CHECK_TRUE(ctx, !ecs_sparse_set_has(&tag_set, e_fake));

    res = ecs_sparse_set_remove(&tag_set, e_large1);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, !ecs_sparse_set_has(&tag_set, e_large1));
    TEST_CHECK_TRUE(ctx, ecs_sparse_set_has(&tag_set, e_large2));

    ecs_sparse_set_cleanup(&tag_set);
}

static const TestCaseDesc k_sparse_set_cases[] = {
    {TEST_CASE_SPARSE_SET_ADD_REMOVE, test_add_get_and_swap_remove},
    {TEST_CASE_SPARSE_SET_PAGING_TAG, test_paging_and_tag_components}};

void test_ecs_sparse_set_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_ECS_SPARSE_SET_SUITE_NAME;
    suite.cases = k_sparse_set_cases;
    suite.case_count = sizeof(k_sparse_set_cases) / sizeof(k_sparse_set_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
