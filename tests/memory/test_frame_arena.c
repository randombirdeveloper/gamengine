#include "memory/test_frame_arena.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_memory_defs.h"
#include "framework/test_assertions.h"
#include "memory/frame_arena.h"
#include "memory/memory_defs.h"
#include "memory/test_frame_arena_defs.h"

static EngineResult frame_arena_oom_operation(Allocator *failing_alloc, void *user_data)
{
    FrameArena frame_arena = {0};
    EngineResult status = ENGINE_RESULT_OK;
    (void)user_data;

    status = frame_arena_create(failing_alloc, TEST_FRAME_CAP_BYTES, MEMORY_CACHE_LINE_BYTES, &frame_arena);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    return frame_arena_destroy(&frame_arena);
}

static void test_frame_cycle_and_watermark(TestCaseContext *ctx)
{
    FrameArena frame_arena = {0};
    Allocator *alloc = NULL;
    void *scratch = NULL;
    size_t peak_used = SIZE_ZERO;

    TEST_CHECK_OK(ctx, frame_arena_create(ctx->allocator, TEST_FRAME_CAP_BYTES, MEMORY_CACHE_LINE_BYTES, &frame_arena));
    alloc = frame_arena_as_allocator(&frame_arena);
    TEST_CHECK_NOT_NULL(ctx, alloc);
    TEST_CHECK_U64_EQ(ctx, frame_arena_current_frame(&frame_arena), U64_ZERO);

    TEST_CHECK_OK(ctx, allocator_alloc(alloc, TEST_FRAME_ALLOC_HEAVY, MEMORY_SIMD_ALIGNMENT_BYTES, &scratch));
    peak_used = frame_arena_used_bytes(&frame_arena);
    TEST_CHECK_TRUE(ctx, peak_used >= TEST_FRAME_ALLOC_HEAVY);

    TEST_CHECK_OK(ctx, frame_arena_begin_frame(&frame_arena));
    TEST_CHECK_U64_EQ(ctx, frame_arena_current_frame(&frame_arena), U64_ONE);
    TEST_CHECK_SIZE_EQ(ctx, frame_arena_used_bytes(&frame_arena), SIZE_ZERO);
    TEST_CHECK_SIZE_EQ(ctx, frame_arena_high_water_mark_bytes(&frame_arena), peak_used);

    TEST_CHECK_OK(ctx, allocator_alloc(alloc, TEST_FRAME_ALLOC_LIGHT, MEMORY_DEFAULT_ALIGNMENT_BYTES, &scratch));
    TEST_CHECK_OK(ctx, frame_arena_begin_frame(&frame_arena));
    TEST_CHECK_U64_EQ(ctx, frame_arena_current_frame(&frame_arena), TEST_FRAME_EXPECTED_INDEX_TWO);
    TEST_CHECK_SIZE_EQ(ctx, frame_arena_high_water_mark_bytes(&frame_arena), peak_used);

    TEST_CHECK_OK(ctx, frame_arena_destroy(&frame_arena));
}

static void test_oom_and_guards(TestCaseContext *ctx)
{
    FrameArena frame_arena = {0};

    TEST_CHECK_RESULT(ctx, frame_arena_create(ctx->allocator, TEST_FRAME_CAP_BYTES, MEMORY_DEFAULT_ALIGNMENT_BYTES, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, frame_arena_create(NULL, TEST_FRAME_CAP_BYTES, MEMORY_DEFAULT_ALIGNMENT_BYTES, &frame_arena), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, frame_arena_begin_frame(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, frame_arena_destroy(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_NULL(ctx, frame_arena_as_allocator(NULL));
    TEST_CHECK_U64_EQ(ctx, frame_arena_current_frame(NULL), U64_ZERO);
    TEST_CHECK_SIZE_EQ(ctx, frame_arena_used_bytes(NULL), SIZE_ZERO);
    TEST_CHECK_SIZE_EQ(ctx, frame_arena_high_water_mark_bytes(NULL), SIZE_ZERO);

    fixture_memory_run_oom_sweep(ctx, frame_arena_oom_operation, NULL, FIXTURE_OOM_DEFAULT_MAX_CALLS);
}

static const TestCaseDesc k_frame_arena_cases[] = {
    {TEST_CASE_FRAME_CYCLE_AND_WATERMARK, test_frame_cycle_and_watermark},
    {TEST_CASE_FRAME_OOM_AND_GUARDS, test_oom_and_guards}
};

void test_frame_arena_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_FRAME_ARENA_SUITE_NAME;
    suite.cases = k_frame_arena_cases;
    suite.case_count = sizeof(k_frame_arena_cases) / sizeof(k_frame_arena_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
