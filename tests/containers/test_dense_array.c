#include "containers/test_dense_array.h"
#include "containers/dense_array.h"
#include "containers/test_dense_array_defs.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_memory_defs.h"
#include "framework/test_assertions.h"

static EngineResult dense_array_oom_operation(Allocator *failing_alloc, void *user_data)
{
    DenseArray arr = {0};
    DenseArrayConfig cfg = {0};
    size_t idx = INDEX_FIRST;
    EngineResult status = ENGINE_RESULT_OK;
    (void)user_data;

    cfg.element_stride_bytes = sizeof(uint32_t);
    cfg.element_alignment_bytes = sizeof(uint32_t);
    cfg.initial_capacity = TEST_DA_INITIAL_SMALL_CAP;

    status = dense_array_create(failing_alloc, &cfg, &arr);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    for (idx = INDEX_FIRST; idx < TEST_DA_PUSH_TOTAL; idx += INDEX_STEP) {
        uint32_t val = (uint32_t)idx;
        status = dense_array_push_back(&arr, &val, NULL);
        if (status != ENGINE_RESULT_OK) {
            EngineResult cleanup_status = dense_array_destroy(&arr);
            (void)cleanup_status;
            return status;
        }
    }
    return dense_array_destroy(&arr);
}

static void test_growth_push_pop_and_swap_remove(TestCaseContext *ctx)
{
    DenseArray arr = {0};
    DenseArrayConfig cfg = {0};
    size_t idx = INDEX_FIRST;
    uint32_t removed = U32_ZERO;
    uint32_t val_a = TEST_DA_VAL_A;
    uint32_t val_b = TEST_DA_VAL_B;
    uint32_t val_c = TEST_DA_VAL_C;

    cfg.element_stride_bytes = sizeof(uint32_t);
    cfg.element_alignment_bytes = sizeof(uint32_t);
    cfg.initial_capacity = SIZE_ZERO;

    TEST_CHECK_OK(ctx, dense_array_create(ctx->allocator, &cfg, &arr));
    for (idx = INDEX_FIRST; idx < TEST_DA_PUSH_TOTAL; idx += INDEX_STEP) {
        uint32_t item = (uint32_t)idx * TEST_DA_VAL_MULTIPLIER;
        size_t out_idx = SIZE_ZERO;
        TEST_CHECK_OK(ctx, dense_array_push_back(&arr, &item, &out_idx));
        TEST_CHECK_SIZE_EQ(ctx, out_idx, idx);
    }

    TEST_CHECK_SIZE_EQ(ctx, dense_array_count(&arr), TEST_DA_PUSH_TOTAL);
    TEST_CHECK_TRUE(ctx, dense_array_capacity(&arr) >= TEST_DA_PUSH_TOTAL);
    TEST_CHECK_NOT_NULL(ctx, dense_array_raw_data(&arr));
    TEST_CHECK_NOT_NULL(ctx, dense_array_raw_data_const(&arr));

    TEST_CHECK_OK(ctx, dense_array_pop_back(&arr, &removed));
    TEST_CHECK_U32_EQ(ctx, removed, (uint32_t)(TEST_DA_PUSH_TOTAL - SIZE_ONE) * TEST_DA_VAL_MULTIPLIER);

    dense_array_clear(&arr);
    TEST_CHECK_SIZE_EQ(ctx, dense_array_count(&arr), SIZE_ZERO);

    TEST_CHECK_OK(ctx, dense_array_push_back(&arr, &val_a, NULL));
    TEST_CHECK_OK(ctx, dense_array_push_back(&arr, &val_b, NULL));
    TEST_CHECK_OK(ctx, dense_array_push_back(&arr, &val_c, NULL));
    TEST_CHECK_SIZE_EQ(ctx, dense_array_count(&arr), TEST_DA_COUNT_THREE);

    TEST_CHECK_OK(ctx, dense_array_swap_remove(&arr, INDEX_FIRST, &removed));
    TEST_CHECK_U32_EQ(ctx, removed, TEST_DA_VAL_A);
    TEST_CHECK_U32_EQ(ctx, *(const uint32_t *)dense_array_get_const(&arr, INDEX_FIRST), TEST_DA_VAL_C);

    TEST_CHECK_OK(ctx, dense_array_swap_remove(&arr, INDEX_SECOND, &removed));
    TEST_CHECK_U32_EQ(ctx, removed, TEST_DA_VAL_B);
    TEST_CHECK_SIZE_EQ(ctx, dense_array_count(&arr), SIZE_ONE);

    TEST_CHECK_OK(ctx, dense_array_destroy(&arr));
}

static void test_bounds_and_oom(TestCaseContext *ctx)
{
    DenseArray arr = {0};
    DenseArrayConfig cfg = {0};

    TEST_CHECK_RESULT(ctx, dense_array_create(NULL, &cfg, &arr), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dense_array_create(ctx->allocator, &cfg, &arr), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    cfg.element_stride_bytes = sizeof(uint32_t);
    cfg.element_alignment_bytes = TEST_DA_BAD_ALIGN;
    TEST_CHECK_RESULT(ctx, dense_array_create(ctx->allocator, &cfg, &arr), ENGINE_RESULT_ERR_INVALID_ALIGNMENT);

    cfg.element_alignment_bytes = sizeof(uint32_t);
    TEST_CHECK_OK(ctx, dense_array_create(ctx->allocator, &cfg, &arr));
    TEST_CHECK_RESULT(ctx, dense_array_pop_back(&arr, NULL), ENGINE_RESULT_ERR_NOT_FOUND);
    TEST_CHECK_RESULT(ctx, dense_array_swap_remove(&arr, TEST_DA_OOB_INDEX, NULL), ENGINE_RESULT_ERR_NOT_FOUND);
    TEST_CHECK_NULL(ctx, dense_array_get_mutable(&arr, INDEX_FIRST));
    TEST_CHECK_NULL(ctx, dense_array_get_const(&arr, INDEX_FIRST));
    TEST_CHECK_OK(ctx, dense_array_destroy(&arr));

    fixture_memory_run_oom_sweep(ctx, dense_array_oom_operation, NULL, FIXTURE_OOM_DEFAULT_MAX_CALLS);
}

static const TestCaseDesc k_dense_array_cases[] = {
    {TEST_CASE_DA_GROWTH_PUSH_POP_SWAP, test_growth_push_pop_and_swap_remove},
    {TEST_CASE_DA_BOUNDS_AND_OOM, test_bounds_and_oom}
};

void test_dense_array_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_DENSE_ARRAY_SUITE_NAME;
    suite.cases = k_dense_array_cases;
    suite.case_count = sizeof(k_dense_array_cases) / sizeof(k_dense_array_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
