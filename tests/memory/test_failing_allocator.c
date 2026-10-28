#include "memory/test_failing_allocator.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "memory/failing_allocator.h"
#include "memory/memory_defs.h"
#include "memory/test_failing_allocator_defs.h"

static void test_single_shot_oom_injection(TestCaseContext *ctx)
{
    FailingAllocator failer = {0};
    Allocator *alloc = NULL;
    void *p1 = NULL;
    void *p2 = NULL;
    void *p3 = NULL;

    TEST_CHECK_OK(ctx, failing_allocator_init(&failer, ctx->allocator, TEST_FAIL_SECOND_CALL, false, &alloc));

    TEST_CHECK_OK(ctx, allocator_alloc(alloc, TEST_FAIL_BLOCK_BYTES, MEMORY_DEFAULT_ALIGNMENT_BYTES, &p1));
    TEST_CHECK_RESULT(
        ctx,
        allocator_alloc(alloc, TEST_FAIL_BLOCK_BYTES, MEMORY_DEFAULT_ALIGNMENT_BYTES, &p2),
        ENGINE_RESULT_ERR_OUT_OF_MEMORY);
    TEST_CHECK_NULL(ctx, p2);
    TEST_CHECK_OK(ctx, allocator_alloc(alloc, TEST_FAIL_BLOCK_BYTES, MEMORY_DEFAULT_ALIGNMENT_BYTES, &p3));
    TEST_CHECK_U64_EQ(ctx, failing_allocator_injected_failures(&failer), U64_ONE);

    TEST_CHECK_OK(ctx, allocator_free(alloc, p3, TEST_FAIL_BLOCK_BYTES));
    TEST_CHECK_OK(ctx, allocator_free(alloc, p1, TEST_FAIL_BLOCK_BYTES));
}

static void test_subsequent_oom_and_guards(TestCaseContext *ctx)
{
    FailingAllocator failer = {0};
    Allocator *alloc = NULL;
    void *p1 = NULL;
    void *p2 = NULL;

    TEST_CHECK_RESULT(ctx, failing_allocator_init(NULL, ctx->allocator, U64_ONE, true, &alloc), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, failing_allocator_init(&failer, NULL, U64_ONE, true, &alloc), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, failing_allocator_init(&failer, ctx->allocator, U64_ONE, true, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_U64_EQ(ctx, failing_allocator_injected_failures(NULL), U64_ZERO);

    TEST_CHECK_OK(ctx, failing_allocator_init(&failer, ctx->allocator, TEST_FAIL_SECOND_CALL, true, &alloc));
    TEST_CHECK_OK(ctx, allocator_alloc(alloc, TEST_FAIL_BLOCK_BYTES, MEMORY_DEFAULT_ALIGNMENT_BYTES, &p1));
    TEST_CHECK_RESULT(
        ctx,
        allocator_realloc(alloc, p1, TEST_FAIL_BLOCK_BYTES, TEST_FAIL_GROWN_BYTES, MEMORY_DEFAULT_ALIGNMENT_BYTES, &p2),
        ENGINE_RESULT_ERR_OUT_OF_MEMORY);
    TEST_CHECK_RESULT(
        ctx,
        allocator_alloc(alloc, TEST_FAIL_BLOCK_BYTES, MEMORY_DEFAULT_ALIGNMENT_BYTES, &p2),
        ENGINE_RESULT_ERR_OUT_OF_MEMORY);
    TEST_CHECK_U64_EQ(ctx, failing_allocator_injected_failures(&failer), TEST_FAIL_EXPECTED_TWO_FAILURES);

    TEST_CHECK_OK(ctx, allocator_free(alloc, p1, TEST_FAIL_BLOCK_BYTES));
}

static const TestCaseDesc k_failing_cases[] = {
    {TEST_CASE_FAIL_SINGLE_SHOT, test_single_shot_oom_injection},
    {TEST_CASE_FAIL_SUBSEQUENT_AND_GUARDS, test_subsequent_oom_and_guards}
};

void test_failing_allocator_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_FAILING_SUITE_NAME;
    suite.cases = k_failing_cases;
    suite.case_count = sizeof(k_failing_cases) / sizeof(k_failing_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
