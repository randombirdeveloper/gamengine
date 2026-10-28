#include "memory/test_tracking_allocator.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "memory/linear_arena.h"
#include "memory/memory_defs.h"
#include "memory/test_tracking_allocator_defs.h"
#include "memory/tracking_allocator.h"

static void test_peak_and_realloc(TestCaseContext *ctx)
{
    TrackingAllocator local_tracker = {0};
    TrackingAllocatorStats stats = {0};
    Allocator *tracked = NULL;
    void *ptr_a = NULL;
    void *ptr_b = NULL;

    TEST_CHECK_RESULT(ctx, tracking_allocator_init(NULL, ctx->allocator, &tracked), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, tracking_allocator_init(&local_tracker, NULL, &tracked), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, tracking_allocator_init(&local_tracker, ctx->allocator, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, tracking_allocator_init(&local_tracker, ctx->allocator, &tracked));
    TEST_CHECK_OK(ctx, allocator_alloc(tracked, TEST_TRACK_SIZE_A, MEMORY_DEFAULT_ALIGNMENT_BYTES, &ptr_a));
    TEST_CHECK_OK(ctx, allocator_alloc(tracked, TEST_TRACK_SIZE_B, MEMORY_SIMD_ALIGNMENT_BYTES, &ptr_b));

    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&local_tracker), TEST_TRACK_SIZE_A + TEST_TRACK_SIZE_B);
    TEST_CHECK_U64_EQ(ctx, tracking_allocator_active_count(&local_tracker), (uint64_t)COUNT_TWO);

    TEST_CHECK_OK(ctx, allocator_free(tracked, ptr_a, TEST_TRACK_SIZE_A));
    TEST_CHECK_OK(
        ctx,
        allocator_realloc(tracked, ptr_b, TEST_TRACK_SIZE_B, TEST_TRACK_SIZE_C, MEMORY_SIMD_ALIGNMENT_BYTES, &ptr_b));

    tracking_allocator_get_stats(&local_tracker, &stats);
    TEST_CHECK_SIZE_EQ(ctx, stats.active_allocated_bytes, TEST_TRACK_SIZE_C);
    TEST_CHECK_TRUE(ctx, stats.peak_allocated_bytes >= TEST_TRACK_SIZE_C);
    TEST_CHECK_U64_EQ(ctx, stats.total_realloc_calls, U64_ONE);
    TEST_CHECK_TRUE(ctx, tracking_allocator_total_alloc_calls(&local_tracker) >= (uint64_t)COUNT_TWO);

    TEST_CHECK_OK(ctx, allocator_free(tracked, ptr_b, TEST_TRACK_SIZE_C));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&local_tracker), SIZE_ZERO);
}

static void test_invalid_free_and_arena_reset(TestCaseContext *ctx)
{
    LinearArena backing_arena = {0};
    TrackingAllocator local_tracker = {0};
    TrackingAllocatorStats stats = {0};
    Allocator *tracked = NULL;
    void *ptr = NULL;

    TEST_CHECK_OK(ctx, tracking_allocator_init(&local_tracker, ctx->allocator, &tracked));
    TEST_CHECK_OK(ctx, allocator_alloc(tracked, TEST_TRACK_SIZE_B, MEMORY_DEFAULT_ALIGNMENT_BYTES, &ptr));
    TEST_CHECK_RESULT(ctx, allocator_free(tracked, ptr, TEST_TRACK_SIZE_A), ENGINE_RESULT_ERR_CORRUPT_STATE);
    tracking_allocator_get_stats(&local_tracker, &stats);
    TEST_CHECK_U32_EQ(ctx, stats.invalid_free_count, COUNT_ONE);
    TEST_CHECK_OK(ctx, allocator_free(tracked, ptr, TEST_TRACK_SIZE_B));

    TEST_CHECK_OK(ctx, linear_arena_create(ctx->allocator, TEST_TRACK_ARENA_BYTES, MEMORY_DEFAULT_ALIGNMENT_BYTES, &backing_arena));
    TEST_CHECK_OK(ctx, tracking_allocator_init(&local_tracker, linear_arena_as_allocator(&backing_arena), &tracked));
    TEST_CHECK_OK(ctx, allocator_alloc(tracked, TEST_TRACK_SIZE_A, MEMORY_DEFAULT_ALIGNMENT_BYTES, &ptr));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&local_tracker), TEST_TRACK_SIZE_A);
    TEST_CHECK_OK(ctx, allocator_reset(tracked));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&local_tracker), SIZE_ZERO);
    TEST_CHECK_OK(ctx, linear_arena_destroy(&backing_arena));
}

static const TestCaseDesc k_tracking_cases[] = {
    {TEST_CASE_TRACK_PEAK_AND_REALLOC, test_peak_and_realloc},
    {TEST_CASE_TRACK_DOUBLE_FREE_AND_RESET, test_invalid_free_and_arena_reset}
};

void test_tracking_allocator_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_TRACKING_SUITE_NAME;
    suite.cases = k_tracking_cases;
    suite.case_count = sizeof(k_tracking_cases) / sizeof(k_tracking_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
