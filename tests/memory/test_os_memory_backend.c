#include "memory/test_os_memory_backend.h"
#include <stdint.h>
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "memory/memory_defs.h"
#include "memory/os_memory_backend.h"
#include "memory/test_os_memory_backend_defs.h"

static void test_alignments_and_realloc(TestCaseContext *ctx)
{
    OsMemoryBackend backend = {0};
    Allocator *alloc = NULL;
    size_t align = MEMORY_MIN_ALIGNMENT_BYTES;
    uint8_t *buf = NULL;

    TEST_CHECK_OK(ctx, os_memory_backend_init(&backend, &alloc));
    TEST_CHECK_NOT_NULL(ctx, alloc);

    for (align = MEMORY_MIN_ALIGNMENT_BYTES; align <= MEMORY_MAX_ALIGNMENT_BYTES; align *= SIZE_TWO) {
        void *ptr = NULL;
        TEST_CHECK_OK(ctx, allocator_alloc(alloc, TEST_OS_BLOCK_SMALL_BYTES, align, &ptr));
        TEST_CHECK_NOT_NULL(ctx, ptr);
        TEST_CHECK_SIZE_EQ(ctx, (size_t)((uintptr_t)ptr & (uintptr_t)(align - SIZE_ONE)), SIZE_ZERO);
        TEST_CHECK_SIZE_EQ(ctx, os_memory_backend_active_bytes(&backend), TEST_OS_BLOCK_SMALL_BYTES);
        TEST_CHECK_U64_EQ(ctx, os_memory_backend_active_blocks(&backend), U64_ONE);
        TEST_CHECK_OK(ctx, allocator_free(alloc, ptr, TEST_OS_BLOCK_SMALL_BYTES));
    }

    TEST_CHECK_OK(ctx, allocator_alloc(alloc, TEST_OS_BLOCK_SMALL_BYTES, MEMORY_CACHE_LINE_BYTES, (void **)&buf));
    memset(buf, TEST_OS_FILL_MARKER, TEST_OS_BLOCK_SMALL_BYTES);
    TEST_CHECK_OK(
        ctx,
        allocator_realloc(
            alloc,
            buf,
            TEST_OS_BLOCK_SMALL_BYTES,
            TEST_OS_BLOCK_LARGE_BYTES,
            MEMORY_CACHE_LINE_BYTES,
            (void **)&buf));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)buf[INDEX_FIRST], (uint32_t)TEST_OS_FILL_MARKER);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)buf[TEST_OS_BLOCK_SMALL_BYTES - SIZE_ONE], (uint32_t)TEST_OS_FILL_MARKER);
    TEST_CHECK_SIZE_EQ(ctx, os_memory_backend_active_bytes(&backend), TEST_OS_BLOCK_LARGE_BYTES);
    TEST_CHECK_OK(ctx, allocator_free(alloc, buf, TEST_OS_BLOCK_LARGE_BYTES));

    TEST_CHECK_SIZE_EQ(ctx, os_memory_backend_active_bytes(&backend), SIZE_ZERO);
    TEST_CHECK_U64_EQ(ctx, os_memory_backend_active_blocks(&backend), U64_ZERO);
}

static void test_guard_and_error_checks(TestCaseContext *ctx)
{
    OsMemoryBackend backend = {0};
    Allocator *alloc = NULL;
    void *ptr = NULL;

    TEST_CHECK_RESULT(ctx, os_memory_backend_init(NULL, &alloc), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, os_memory_backend_init(&backend, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_SIZE_EQ(ctx, os_memory_backend_active_bytes(NULL), SIZE_ZERO);
    TEST_CHECK_U64_EQ(ctx, os_memory_backend_active_blocks(NULL), U64_ZERO);

    TEST_CHECK_OK(ctx, os_memory_backend_init(&backend, &alloc));
    TEST_CHECK_RESULT(ctx, allocator_reset(alloc), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, allocator_alloc(alloc, TEST_OS_BLOCK_SMALL_BYTES, MEMORY_DEFAULT_ALIGNMENT_BYTES, &ptr));
    TEST_CHECK_RESULT(
        ctx,
        allocator_free(alloc, ptr, TEST_OS_WRONG_FREE_BYTES),
        ENGINE_RESULT_ERR_CORRUPT_STATE);
    TEST_CHECK_OK(ctx, allocator_free(alloc, ptr, TEST_OS_BLOCK_SMALL_BYTES));
    TEST_CHECK_SIZE_EQ(ctx, os_memory_backend_active_bytes(&backend), SIZE_ZERO);
}

static const TestCaseDesc k_os_memory_cases[] = {
    {TEST_CASE_OS_ALIGNMENTS_AND_REALLOC, test_alignments_and_realloc},
    {TEST_CASE_OS_GUARD_AND_ERROR_CHECKS, test_guard_and_error_checks}
};

void test_os_memory_backend_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_OS_MEMORY_SUITE_NAME;
    suite.cases = k_os_memory_cases;
    suite.case_count = sizeof(k_os_memory_cases) / sizeof(k_os_memory_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
