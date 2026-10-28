#include "containers/test_ring_buffer.h"
#include "containers/ring_buffer.h"
#include "containers/test_ring_buffer_defs.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_memory_defs.h"
#include "framework/test_assertions.h"

static EngineResult ring_buffer_oom_operation(Allocator *failing_alloc, void *user_data)
{
    RingBuffer ring = {0};
    RingBufferConfig cfg = {0};
    EngineResult status = ENGINE_RESULT_OK;
    (void)user_data;

    cfg.element_stride_bytes = sizeof(uint32_t);
    cfg.element_alignment_bytes = sizeof(uint32_t);
    cfg.element_capacity = TEST_RB_CAPACITY;

    status = ring_buffer_create(failing_alloc, &cfg, &ring);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    return ring_buffer_destroy(&ring);
}

static void test_wrap_overwrite_and_offset(TestCaseContext *ctx)
{
    RingBuffer ring = {0};
    RingBufferConfig cfg = {0};
    uint32_t v10 = TEST_RB_VAL_10;
    uint32_t v20 = TEST_RB_VAL_20;
    uint32_t v30 = TEST_RB_VAL_30;
    uint32_t v40 = TEST_RB_VAL_40;
    uint32_t v50 = TEST_RB_VAL_50;
    uint32_t v60 = TEST_RB_VAL_60;
    uint32_t popped = U32_ZERO;

    cfg.element_stride_bytes = sizeof(uint32_t);
    cfg.element_alignment_bytes = sizeof(uint32_t);
    cfg.element_capacity = TEST_RB_CAPACITY;

    TEST_CHECK_OK(ctx, ring_buffer_create(ctx->allocator, &cfg, &ring));
    TEST_CHECK_TRUE(ctx, ring_buffer_is_empty(&ring));
    TEST_CHECK_SIZE_EQ(ctx, ring_buffer_capacity(&ring), TEST_RB_CAPACITY);

    TEST_CHECK_OK(ctx, ring_buffer_push_back(&ring, &v10));
    TEST_CHECK_OK(ctx, ring_buffer_push_back(&ring, &v20));
    TEST_CHECK_OK(ctx, ring_buffer_push_back(&ring, &v30));
    TEST_CHECK_OK(ctx, ring_buffer_push_back(&ring, &v40));
    TEST_CHECK_TRUE(ctx, ring_buffer_is_full(&ring));
    TEST_CHECK_RESULT(ctx, ring_buffer_push_back(&ring, &v50), ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);

    TEST_CHECK_OK(ctx, ring_buffer_pop_front(&ring, &popped));
    TEST_CHECK_U32_EQ(ctx, popped, TEST_RB_VAL_10);
    TEST_CHECK_OK(ctx, ring_buffer_push_back(&ring, &v50));

    TEST_CHECK_OK(ctx, ring_buffer_push_overwrite(&ring, &v60));
    TEST_CHECK_U32_EQ(ctx, *(const uint32_t *)ring_buffer_peek_front_const(&ring), TEST_RB_VAL_30);
    TEST_CHECK_U32_EQ(
        ctx,
        *(const uint32_t *)ring_buffer_at_offset_const(&ring, TEST_RB_OFFSET_LAST),
        TEST_RB_VAL_60);
    TEST_CHECK_NULL(ctx, ring_buffer_at_offset_const(&ring, TEST_RB_CAPACITY));

    ring_buffer_clear(&ring);
    TEST_CHECK_TRUE(ctx, ring_buffer_is_empty(&ring));
    TEST_CHECK_RESULT(ctx, ring_buffer_pop_front(&ring, &popped), ENGINE_RESULT_ERR_NOT_FOUND);
    TEST_CHECK_OK(ctx, ring_buffer_destroy(&ring));
}

static void test_guards_and_oom(TestCaseContext *ctx)
{
    RingBuffer ring = {0};
    RingBufferConfig bad_cfg = {0};

    TEST_CHECK_RESULT(ctx, ring_buffer_create(NULL, &bad_cfg, &ring), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, ring_buffer_create(ctx->allocator, &bad_cfg, &ring), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, ring_buffer_destroy(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_NULL(ctx, ring_buffer_peek_front_const(NULL));

    fixture_memory_run_oom_sweep(ctx, ring_buffer_oom_operation, NULL, FIXTURE_OOM_DEFAULT_MAX_CALLS);
}

static const TestCaseDesc k_ring_buffer_cases[] = {
    {TEST_CASE_RB_WRAP_OVERWRITE_AND_OFFSET, test_wrap_overwrite_and_offset},
    {TEST_CASE_RB_GUARDS_AND_OOM, test_guards_and_oom}
};

void test_ring_buffer_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_RING_BUFFER_SUITE_NAME;
    suite.cases = k_ring_buffer_cases;
    suite.case_count = sizeof(k_ring_buffer_cases) / sizeof(k_ring_buffer_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
