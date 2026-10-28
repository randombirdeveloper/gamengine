#include "memory/test_linear_arena.h"
#include <stdint.h>
#include <string.h>
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_memory_defs.h"
#include "framework/test_assertions.h"
#include "memory/linear_arena.h"
#include "memory/memory_defs.h"
#include "memory/test_linear_arena_defs.h"

static EngineResult arena_oom_operation(Allocator *failing_alloc, void *user_data)
{
    LinearArena arena = {0};
    void *ptr = NULL;
    EngineResult status = ENGINE_RESULT_OK;
    (void)user_data;

    status = linear_arena_create(failing_alloc, TEST_ARENA_CAP_BYTES, MEMORY_CACHE_LINE_BYTES, &arena);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    status = allocator_alloc(linear_arena_as_allocator(&arena), TEST_ARENA_CHUNK_A, MEMORY_SIMD_ALIGNMENT_BYTES, &ptr);
    if (status != ENGINE_RESULT_OK) {
        EngineResult cleanup_status = linear_arena_destroy(&arena);
        (void)cleanup_status;
        return status;
    }
    return linear_arena_destroy(&arena);
}

static void test_alignment_and_markers(TestCaseContext *ctx)
{
    LinearArena arena = {0};
    LinearArena other_arena = {0};
    LinearArenaMarker marker = {0};
    LinearArenaMarker foreign_marker = {0};
    Allocator *alloc = NULL;
    void *p_unaligned = NULL;
    void *p16 = NULL;
    void *p32 = NULL;
    void *p64 = NULL;
    size_t saved_used = SIZE_ZERO;

    TEST_CHECK_OK(ctx, linear_arena_create(ctx->allocator, TEST_ARENA_CAP_BYTES, MEMORY_CACHE_LINE_BYTES, &arena));
    alloc = linear_arena_as_allocator(&arena);
    TEST_CHECK_NOT_NULL(ctx, alloc);

    TEST_CHECK_OK(ctx, allocator_alloc(alloc, TEST_ARENA_SMALL_SLICE, MEMORY_MIN_ALIGNMENT_BYTES, &p_unaligned));
    TEST_CHECK_OK(ctx, allocator_alloc(alloc, TEST_ARENA_SMALL_SLICE, MEMORY_DEFAULT_ALIGNMENT_BYTES, &p16));
    TEST_CHECK_SIZE_EQ(ctx, (size_t)((uintptr_t)p16 & (uintptr_t)(MEMORY_DEFAULT_ALIGNMENT_BYTES - SIZE_ONE)), SIZE_ZERO);

    TEST_CHECK_OK(ctx, linear_arena_save_marker(&arena, &marker));
    saved_used = linear_arena_used_bytes(&arena);

    TEST_CHECK_OK(ctx, allocator_alloc(alloc, TEST_ARENA_CHUNK_A, MEMORY_SIMD_ALIGNMENT_BYTES, &p32));
    TEST_CHECK_SIZE_EQ(ctx, (size_t)((uintptr_t)p32 & (uintptr_t)(MEMORY_SIMD_ALIGNMENT_BYTES - SIZE_ONE)), SIZE_ZERO);
    TEST_CHECK_OK(ctx, allocator_alloc(alloc, TEST_ARENA_CHUNK_B, MEMORY_CACHE_LINE_BYTES, &p64));
    TEST_CHECK_SIZE_EQ(ctx, (size_t)((uintptr_t)p64 & (uintptr_t)(MEMORY_CACHE_LINE_BYTES - SIZE_ONE)), SIZE_ZERO);
    TEST_CHECK_TRUE(ctx, linear_arena_peak_bytes(&arena) > saved_used);

    TEST_CHECK_OK(ctx, linear_arena_restore_marker(&arena, marker));
    TEST_CHECK_SIZE_EQ(ctx, linear_arena_used_bytes(&arena), saved_used);

    TEST_CHECK_OK(ctx, linear_arena_create(ctx->allocator, TEST_ARENA_EXTERNAL_BYTES, MEMORY_DEFAULT_ALIGNMENT_BYTES, &other_arena));
    TEST_CHECK_OK(ctx, linear_arena_save_marker(&other_arena, &foreign_marker));
    TEST_CHECK_RESULT(ctx, linear_arena_restore_marker(&arena, foreign_marker), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, linear_arena_destroy(&other_arena));
    TEST_CHECK_OK(ctx, linear_arena_destroy(&arena));
}

static void test_realloc_and_external_buffer(TestCaseContext *ctx)
{
    uint8_t stack_buf[TEST_ARENA_EXTERNAL_BYTES] = {0};
    LinearArena arena = {0};
    Allocator *alloc = NULL;
    uint8_t *first = NULL;
    uint8_t *grown = NULL;
    void *overflow_ptr = NULL;

    TEST_CHECK_OK(ctx, linear_arena_init_from_buffer(stack_buf, TEST_ARENA_EXTERNAL_BYTES, &arena));
    alloc = linear_arena_as_allocator(&arena);

    TEST_CHECK_OK(ctx, allocator_alloc(alloc, TEST_ARENA_CHUNK_A, MEMORY_DEFAULT_ALIGNMENT_BYTES, (void **)&first));
    memset(first, TEST_ARENA_PATTERN, TEST_ARENA_CHUNK_A);
    TEST_CHECK_OK(
        ctx,
        allocator_realloc(alloc, first, TEST_ARENA_CHUNK_A, TEST_ARENA_CHUNK_B, MEMORY_DEFAULT_ALIGNMENT_BYTES, (void **)&grown));
    TEST_CHECK_TRUE(ctx, first == grown);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)grown[TEST_ARENA_CHUNK_A - SIZE_ONE], (uint32_t)TEST_ARENA_PATTERN);

    TEST_CHECK_RESULT(
        ctx,
        allocator_alloc(alloc, TEST_ARENA_EXTERNAL_BYTES, MEMORY_DEFAULT_ALIGNMENT_BYTES, &overflow_ptr),
        ENGINE_RESULT_ERR_OUT_OF_MEMORY);

    TEST_CHECK_OK(ctx, allocator_reset(alloc));
    TEST_CHECK_SIZE_EQ(ctx, linear_arena_used_bytes(&arena), SIZE_ZERO);
    TEST_CHECK_SIZE_EQ(ctx, linear_arena_remaining_bytes(&arena), TEST_ARENA_EXTERNAL_BYTES);
    TEST_CHECK_OK(ctx, linear_arena_destroy(&arena));
}

static void test_oom_and_guards(TestCaseContext *ctx)
{
    LinearArena arena = {0};

    TEST_CHECK_RESULT(ctx, linear_arena_create(NULL, TEST_ARENA_CAP_BYTES, MEMORY_DEFAULT_ALIGNMENT_BYTES, &arena), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, linear_arena_create(ctx->allocator, SIZE_ZERO, MEMORY_DEFAULT_ALIGNMENT_BYTES, &arena), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, linear_arena_init_from_buffer(NULL, TEST_ARENA_EXTERNAL_BYTES, &arena), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, linear_arena_destroy(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_NULL(ctx, linear_arena_as_allocator(NULL));

    fixture_memory_run_oom_sweep(ctx, arena_oom_operation, NULL, FIXTURE_OOM_DEFAULT_MAX_CALLS);
}

static const TestCaseDesc k_linear_arena_cases[] = {
    {TEST_CASE_ARENA_ALIGN_AND_MARKERS, test_alignment_and_markers},
    {TEST_CASE_ARENA_REALLOC_AND_EXTERNAL, test_realloc_and_external_buffer},
    {TEST_CASE_ARENA_OOM_AND_GUARDS, test_oom_and_guards}
};

void test_linear_arena_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_LINEAR_ARENA_SUITE_NAME;
    suite.cases = k_linear_arena_cases;
    suite.case_count = sizeof(k_linear_arena_cases) / sizeof(k_linear_arena_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
