#include "memory/test_allocator.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "memory/allocator.h"
#include "memory/memory_defs.h"
#include "memory/test_allocator_defs.h"

static void test_checked_math_and_alignments(TestCaseContext *ctx)
{
    size_t result_val = SIZE_ZERO;

    TEST_CHECK_FALSE(ctx, memory_is_power_of_two(SIZE_ZERO));
    TEST_CHECK_TRUE(ctx, memory_is_power_of_two(SIZE_ONE));
    TEST_CHECK_FALSE(ctx, memory_is_power_of_two(TEST_ALLOC_NON_POW2_THREE));
    TEST_CHECK_TRUE(ctx, memory_is_power_of_two(MEMORY_SIMD_ALIGNMENT_BYTES));

    TEST_CHECK_FALSE(ctx, memory_is_valid_alignment(SIZE_ZERO));
    TEST_CHECK_FALSE(ctx, memory_is_valid_alignment(TEST_ALLOC_NON_POW2_SIX));
    TEST_CHECK_FALSE(ctx, memory_is_valid_alignment(TEST_ALLOC_TOO_LARGE_ALIGN));
    TEST_CHECK_TRUE(ctx, memory_is_valid_alignment(MEMORY_MAX_ALIGNMENT_BYTES));

    TEST_CHECK_OK(ctx, memory_align_up_checked(TEST_ALLOC_UNALIGNED_SEVEN, MEMORY_DEFAULT_ALIGNMENT_BYTES, &result_val));
    TEST_CHECK_SIZE_EQ(ctx, result_val, TEST_ALLOC_ALIGNED_SIXTEEN);
    TEST_CHECK_RESULT(
        ctx,
        memory_align_up_checked(SIZE_MAX, MEMORY_DEFAULT_ALIGNMENT_BYTES, &result_val),
        ENGINE_RESULT_ERR_NUMERIC_OVERFLOW);
    TEST_CHECK_RESULT(
        ctx,
        memory_align_up_checked(SIZE_ONE, TEST_ALLOC_NON_POW2_THREE, &result_val),
        ENGINE_RESULT_ERR_INVALID_ALIGNMENT);

    TEST_CHECK_RESULT(ctx, memory_add_size_checked(SIZE_MAX, SIZE_ONE, &result_val), ENGINE_RESULT_ERR_NUMERIC_OVERFLOW);
    TEST_CHECK_RESULT(
        ctx,
        memory_multiply_size_checked(SIZE_MAX, SIZE_TWO, &result_val),
        ENGINE_RESULT_ERR_NUMERIC_OVERFLOW);
    TEST_CHECK_OK(
        ctx,
        memory_multiply_size_checked(TEST_ALLOC_COUNT_EIGHT, TEST_ALLOC_STRIDE_EIGHT, &result_val));
    TEST_CHECK_SIZE_EQ(ctx, result_val, TEST_ALLOC_TOTAL_SIXTY_FOUR);
}

static void test_vtable_dispatch_and_guards(TestCaseContext *ctx)
{
    uint8_t *block = NULL;
    size_t idx = INDEX_FIRST;
    Allocator empty_alloc = {0};

    TEST_CHECK_RESULT(ctx, allocator_alloc(NULL, TEST_ALLOC_ALIGNED_SIXTEEN, MEMORY_DEFAULT_ALIGNMENT_BYTES, (void **)&block), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, allocator_alloc(&empty_alloc, TEST_ALLOC_ALIGNED_SIXTEEN, MEMORY_DEFAULT_ALIGNMENT_BYTES, (void **)&block), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, allocator_alloc(ctx->allocator, SIZE_ZERO, MEMORY_DEFAULT_ALIGNMENT_BYTES, (void **)&block), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, allocator_alloc(ctx->allocator, TEST_ALLOC_ALIGNED_SIXTEEN, TEST_ALLOC_NON_POW2_THREE, (void **)&block), ENGINE_RESULT_ERR_INVALID_ALIGNMENT);

    TEST_CHECK_RESULT(
        ctx,
        allocator_alloc_array_zeroed(ctx->allocator, SIZE_MAX, SIZE_TWO, MEMORY_DEFAULT_ALIGNMENT_BYTES, (void **)&block),
        ENGINE_RESULT_ERR_NUMERIC_OVERFLOW);

    TEST_CHECK_OK(
        ctx,
        allocator_alloc_array_zeroed(
            ctx->allocator,
            TEST_ALLOC_COUNT_EIGHT,
            TEST_ALLOC_STRIDE_EIGHT,
            MEMORY_SIMD_ALIGNMENT_BYTES,
            (void **)&block));
    TEST_CHECK_NOT_NULL(ctx, block);
    for (idx = INDEX_FIRST; idx < TEST_ALLOC_TOTAL_SIXTY_FOUR; idx += INDEX_STEP) {
        TEST_CHECK_U32_EQ(ctx, (uint32_t)block[idx], U32_ZERO);
    }

    memset(block, TEST_ALLOC_PATTERN_BYTE, TEST_ALLOC_TOTAL_SIXTY_FOUR);
    TEST_CHECK_OK(
        ctx,
        allocator_realloc(
            ctx->allocator,
            block,
            TEST_ALLOC_TOTAL_SIXTY_FOUR,
            TEST_ALLOC_GROWN_ONE_TWENTY_EIGHT,
            MEMORY_SIMD_ALIGNMENT_BYTES,
            (void **)&block));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)block[INDEX_FIRST], (uint32_t)TEST_ALLOC_PATTERN_BYTE);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)block[TEST_ALLOC_TOTAL_SIXTY_FOUR - SIZE_ONE], (uint32_t)TEST_ALLOC_PATTERN_BYTE);

    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, NULL, SIZE_ZERO));
    TEST_CHECK_RESULT(ctx, allocator_free(ctx->allocator, NULL, SIZE_ONE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, block, TEST_ALLOC_GROWN_ONE_TWENTY_EIGHT));
}

static const TestCaseDesc k_allocator_cases[] = {
    {TEST_CASE_ALLOC_OVERFLOW_MATH, test_checked_math_and_alignments},
    {TEST_CASE_ALLOC_VTABLE_DISPATCH, test_vtable_dispatch_and_guards}
};

void test_allocator_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_ALLOCATOR_SUITE_NAME;
    suite.cases = k_allocator_cases;
    suite.case_count = sizeof(k_allocator_cases) / sizeof(k_allocator_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
