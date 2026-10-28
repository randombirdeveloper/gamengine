#include "memory/test_pool_allocator.h"
#include <stdint.h>
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_memory_defs.h"
#include "framework/test_assertions.h"
#include "memory/memory_defs.h"
#include "memory/pool_allocator.h"
#include "memory/test_pool_allocator_defs.h"

static EngineResult pool_oom_operation(Allocator *failing_alloc, void *user_data)
{
    PoolAllocator pool = {0};
    PoolAllocatorConfig cfg = {0};
    EngineResult status = ENGINE_RESULT_OK;
    (void)user_data;

    cfg.slot_payload_bytes = TEST_POOL_PAYLOAD_BYTES;
    cfg.slot_alignment_bytes = MEMORY_CACHE_LINE_BYTES;
    cfg.slot_capacity = TEST_POOL_SLOT_CAP;

    status = pool_allocator_create(failing_alloc, &cfg, &pool);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    return pool_allocator_destroy(&pool);
}

static void test_exhaustion_reuse_and_guards(TestCaseContext *ctx)
{
    PoolAllocator pool = {0};
    PoolAllocatorConfig cfg = {0};
    Allocator *alloc = NULL;
    void *slots[TEST_POOL_SLOT_CAP] = {0};
    void *extra = NULL;
    size_t idx = INDEX_FIRST;

    cfg.slot_payload_bytes = TEST_POOL_PAYLOAD_BYTES;
    cfg.slot_alignment_bytes = MEMORY_CACHE_LINE_BYTES;
    cfg.slot_capacity = TEST_POOL_SLOT_CAP;

    TEST_CHECK_OK(ctx, pool_allocator_create(ctx->allocator, &cfg, &pool));
    alloc = pool_allocator_as_allocator(&pool);
    TEST_CHECK_NOT_NULL(ctx, alloc);

    for (idx = INDEX_FIRST; idx < TEST_POOL_SLOT_CAP; idx += INDEX_STEP) {
        size_t req_align = (idx == INDEX_FIRST) ? MEMORY_DEFAULT_ALIGNMENT_BYTES
                         : (idx == INDEX_SECOND) ? MEMORY_SIMD_ALIGNMENT_BYTES
                                                 : MEMORY_CACHE_LINE_BYTES;
        TEST_CHECK_OK(ctx, allocator_alloc(alloc, TEST_POOL_PAYLOAD_BYTES, req_align, &slots[idx]));
        TEST_CHECK_SIZE_EQ(ctx, (size_t)((uintptr_t)slots[idx] & (uintptr_t)(req_align - SIZE_ONE)), SIZE_ZERO);
    }

    TEST_CHECK_SIZE_EQ(ctx, pool_allocator_used_slots(&pool), TEST_POOL_SLOT_CAP);
    TEST_CHECK_SIZE_EQ(ctx, pool_allocator_available_slots(&pool), SIZE_ZERO);
    TEST_CHECK_RESULT(
        ctx,
        allocator_alloc(alloc, TEST_POOL_PAYLOAD_BYTES, MEMORY_DEFAULT_ALIGNMENT_BYTES, &extra),
        ENGINE_RESULT_ERR_OUT_OF_MEMORY);
    TEST_CHECK_RESULT(
        ctx,
        allocator_alloc(alloc, TEST_POOL_OVERSIZED_BYTES, MEMORY_DEFAULT_ALIGNMENT_BYTES, &extra),
        ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);

    TEST_CHECK_OK(ctx, allocator_free(alloc, slots[INDEX_SECOND], TEST_POOL_PAYLOAD_BYTES));
    TEST_CHECK_RESULT(
        ctx,
        allocator_free(alloc, slots[INDEX_SECOND], TEST_POOL_PAYLOAD_BYTES),
        ENGINE_RESULT_ERR_CORRUPT_STATE);

    TEST_CHECK_OK(ctx, allocator_alloc(alloc, TEST_POOL_PAYLOAD_BYTES, MEMORY_CACHE_LINE_BYTES, &extra));
    TEST_CHECK_TRUE(ctx, extra == slots[INDEX_SECOND]);

    TEST_CHECK_OK(ctx, allocator_reset(alloc));
    TEST_CHECK_SIZE_EQ(ctx, pool_allocator_used_slots(&pool), SIZE_ZERO);
    TEST_CHECK_OK(ctx, pool_allocator_destroy(&pool));
}

static void test_oom_and_invalid_args(TestCaseContext *ctx)
{
    PoolAllocator pool = {0};
    PoolAllocatorConfig bad_cfg = {0};

    TEST_CHECK_RESULT(ctx, pool_allocator_create(NULL, &bad_cfg, &pool), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, pool_allocator_create(ctx->allocator, NULL, &pool), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, pool_allocator_create(ctx->allocator, &bad_cfg, &pool), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, pool_allocator_destroy(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    fixture_memory_run_oom_sweep(ctx, pool_oom_operation, NULL, FIXTURE_OOM_DEFAULT_MAX_CALLS);
}

static const TestCaseDesc k_pool_cases[] = {
    {TEST_CASE_POOL_EXHAUSTION_AND_REUSE, test_exhaustion_reuse_and_guards},
    {TEST_CASE_POOL_OOM_AND_INVALID_ARGS, test_oom_and_invalid_args}
};

void test_pool_allocator_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_POOL_SUITE_NAME;
    suite.cases = k_pool_cases;
    suite.case_count = sizeof(k_pool_cases) / sizeof(k_pool_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
