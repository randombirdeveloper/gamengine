#include "memory/test_freelist_allocator.h"
#include <stdint.h>
#include <string.h>
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_memory_defs.h"
#include "framework/test_assertions.h"
#include "memory/freelist_allocator.h"
#include "memory/memory_defs.h"
#include "memory/test_freelist_allocator_defs.h"

static EngineResult freelist_oom_operation(Allocator *failing_alloc, void *user_data)
{
    FreeListAllocator fl = {0};
    EngineResult status = ENGINE_RESULT_OK;
    (void)user_data;

    status = freelist_allocator_create(failing_alloc, TEST_FL_CAPACITY_BYTES, MEMORY_CACHE_LINE_BYTES, &fl);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    return freelist_allocator_destroy(&fl);
}

static void test_split_and_coalesce(TestCaseContext *ctx)
{
    FreeListAllocator fl = {0};
    Allocator *alloc = NULL;
    void *a = NULL;
    void *b = NULL;
    void *c = NULL;
    void *large = NULL;
    size_t initial_free = SIZE_ZERO;

    TEST_CHECK_OK(ctx, freelist_allocator_create(ctx->allocator, TEST_FL_CAPACITY_BYTES, MEMORY_CACHE_LINE_BYTES, &fl));
    alloc = freelist_allocator_as_allocator(&fl);
    initial_free = freelist_allocator_free_bytes(&fl);

    TEST_CHECK_OK(ctx, allocator_alloc(alloc, TEST_FL_BLOCK_A_BYTES, MEMORY_DEFAULT_ALIGNMENT_BYTES, &a));
    TEST_CHECK_OK(ctx, allocator_alloc(alloc, TEST_FL_BLOCK_B_BYTES, MEMORY_SIMD_ALIGNMENT_BYTES, &b));
    TEST_CHECK_OK(ctx, allocator_alloc(alloc, TEST_FL_BLOCK_C_BYTES, MEMORY_CACHE_LINE_BYTES, &c));

    TEST_CHECK_SIZE_EQ(ctx, (size_t)((uintptr_t)a & (uintptr_t)(MEMORY_DEFAULT_ALIGNMENT_BYTES - SIZE_ONE)), SIZE_ZERO);
    TEST_CHECK_SIZE_EQ(ctx, (size_t)((uintptr_t)b & (uintptr_t)(MEMORY_SIMD_ALIGNMENT_BYTES - SIZE_ONE)), SIZE_ZERO);
    TEST_CHECK_SIZE_EQ(ctx, (size_t)((uintptr_t)c & (uintptr_t)(MEMORY_CACHE_LINE_BYTES - SIZE_ONE)), SIZE_ZERO);

    TEST_CHECK_OK(ctx, allocator_free(alloc, a, TEST_FL_BLOCK_A_BYTES));
    TEST_CHECK_OK(ctx, allocator_free(alloc, c, TEST_FL_BLOCK_C_BYTES));
    TEST_CHECK_OK(ctx, allocator_free(alloc, b, TEST_FL_BLOCK_B_BYTES));

    TEST_CHECK_SIZE_EQ(ctx, freelist_allocator_active_allocations(&fl), SIZE_ZERO);
    TEST_CHECK_SIZE_EQ(ctx, freelist_allocator_free_bytes(&fl), initial_free);

    TEST_CHECK_OK(ctx, allocator_alloc(alloc, TEST_FL_FULL_SPAN_ALLOC, MEMORY_CACHE_LINE_BYTES, &large));
    TEST_CHECK_NOT_NULL(ctx, large);
    TEST_CHECK_OK(ctx, allocator_free(alloc, large, TEST_FL_FULL_SPAN_ALLOC));

    TEST_CHECK_OK(ctx, freelist_allocator_destroy(&fl));
}

static void test_realloc_double_free_and_oom(TestCaseContext *ctx)
{
    FreeListAllocator fl = {0};
    Allocator *alloc = NULL;
    uint8_t *buf = NULL;
    void *overflow_ptr = NULL;

    TEST_CHECK_RESULT(
        ctx,
        freelist_allocator_create(ctx->allocator, TEST_FL_TINY_INVALID_CAP, MEMORY_DEFAULT_ALIGNMENT_BYTES, &fl),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, freelist_allocator_destroy(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, freelist_allocator_create(ctx->allocator, TEST_FL_CAPACITY_BYTES, MEMORY_DEFAULT_ALIGNMENT_BYTES, &fl));
    alloc = freelist_allocator_as_allocator(&fl);

    TEST_CHECK_OK(ctx, allocator_alloc(alloc, TEST_FL_BLOCK_A_BYTES, MEMORY_DEFAULT_ALIGNMENT_BYTES, (void **)&buf));
    memset(buf, TEST_FL_FILL_BYTE, TEST_FL_BLOCK_A_BYTES);
    TEST_CHECK_OK(
        ctx,
        allocator_realloc(alloc, buf, TEST_FL_BLOCK_A_BYTES, TEST_FL_BLOCK_B_BYTES, MEMORY_SIMD_ALIGNMENT_BYTES, (void **)&buf));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)buf[TEST_FL_BLOCK_A_BYTES - SIZE_ONE], (uint32_t)TEST_FL_FILL_BYTE);

    TEST_CHECK_RESULT(
        ctx,
        allocator_alloc(alloc, TEST_FL_CAPACITY_BYTES, MEMORY_DEFAULT_ALIGNMENT_BYTES, &overflow_ptr),
        ENGINE_RESULT_ERR_OUT_OF_MEMORY);

    TEST_CHECK_OK(ctx, allocator_free(alloc, buf, TEST_FL_BLOCK_B_BYTES));
    TEST_CHECK_RESULT(ctx, allocator_free(alloc, buf, TEST_FL_BLOCK_B_BYTES), ENGINE_RESULT_ERR_CORRUPT_STATE);

    TEST_CHECK_OK(ctx, allocator_reset(alloc));
    TEST_CHECK_OK(ctx, freelist_allocator_destroy(&fl));

    fixture_memory_run_oom_sweep(ctx, freelist_oom_operation, NULL, FIXTURE_OOM_DEFAULT_MAX_CALLS);
}

static const TestCaseDesc k_freelist_cases[] = {
    {TEST_CASE_FL_SPLIT_AND_COALESCE, test_split_and_coalesce},
    {TEST_CASE_FL_REALLOC_OOM_AND_GUARDS, test_realloc_double_free_and_oom}
};

void test_freelist_allocator_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_FREELIST_SUITE_NAME;
    suite.cases = k_freelist_cases;
    suite.case_count = sizeof(k_freelist_cases) / sizeof(k_freelist_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
