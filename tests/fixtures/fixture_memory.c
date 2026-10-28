#include "fixtures/fixture_memory.h"
#include <stdbool.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "memory/failing_allocator.h"
#include "memory/os_memory_backend.h"
#include "memory/tracking_allocator.h"

void fixture_memory_run_oom_sweep(
    TestCaseContext *ctx,
    FixtureOomOperationFn operation_fn,
    void *user_data,
    uint64_t max_call_sweep_limit)
{
    uint64_t fail_idx = U64_ONE;
    bool observed_oom = false;
    bool observed_completion = false;

    TEST_CHECK_TRUE(ctx, operation_fn != NULL);
    if (operation_fn == NULL) {
        return;
    }

    for (fail_idx = U64_ONE; fail_idx <= max_call_sweep_limit; fail_idx += U64_ONE) {
        OsMemoryBackend os_backend = {0};
        TrackingAllocator tracker = {0};
        FailingAllocator failer = {0};
        TrackingAllocatorStats stats = {0};
        Allocator *os_alloc = NULL;
        Allocator *tracked_alloc = NULL;
        Allocator *failing_alloc = NULL;
        EngineResult status = ENGINE_RESULT_OK;

        TEST_CHECK_OK(ctx, os_memory_backend_init(&os_backend, &os_alloc));
        TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, os_alloc, &tracked_alloc));
        TEST_CHECK_OK(ctx, failing_allocator_init(&failer, tracked_alloc, fail_idx, true, &failing_alloc));

        status = operation_fn(failing_alloc, user_data);
        tracking_allocator_get_stats(&tracker, &stats);

        TEST_CHECK_SIZE_EQ(ctx, stats.active_allocated_bytes, SIZE_ZERO);
        TEST_CHECK_U64_EQ(ctx, stats.active_allocation_count, U64_ZERO);
        TEST_CHECK_U32_EQ(ctx, stats.invalid_free_count, COUNT_ZERO);
        TEST_CHECK_U32_EQ(ctx, stats.alignment_violation_count, COUNT_ZERO);
        TEST_CHECK_SIZE_EQ(ctx, os_memory_backend_active_bytes(&os_backend), SIZE_ZERO);
        TEST_CHECK_U64_EQ(ctx, os_memory_backend_active_blocks(&os_backend), U64_ZERO);

        if (failing_allocator_injected_failures(&failer) > U64_ZERO) {
            TEST_CHECK_RESULT(ctx, status, ENGINE_RESULT_ERR_OUT_OF_MEMORY);
            observed_oom = true;
        } else {
            TEST_CHECK_OK(ctx, status);
            observed_completion = true;
            break;
        }
    }

    TEST_CHECK_TRUE(ctx, observed_oom);
    TEST_CHECK_TRUE(ctx, observed_completion);
}
