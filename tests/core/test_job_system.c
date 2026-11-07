#include "core/test_job_system.h"
#include "core/job_system.h"
#include "core/test_job_system_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_memory_defs.h"
#include "framework/test_assertions.h"

typedef struct TestJobPayload {
    uint32_t accumulator;
    uint32_t worker_mask;
} TestJobPayload;

static void test_single_job_fn(void *user_data)
{
    TestJobPayload *payload = (TestJobPayload *)user_data;
    if (payload != NULL) {
        payload->accumulator += TEST_JOB_SINGLE_DELTA;
    }
}

static void test_dispatch_job_fn(
    uint32_t start_index,
    uint32_t count,
    void *user_data,
    uint32_t worker_index)
{
    TestJobPayload *payload = (TestJobPayload *)user_data;
    if (payload == NULL) {
        return;
    }
    payload->worker_mask |= (U32_ONE << worker_index);
    for (uint32_t i = U32_ZERO; i < count; ++i) {
        payload->accumulator += (start_index + i);
    }
}

static EngineResult job_system_oom_operation(Allocator *failing_alloc, void *user_data)
{
    JobSystem *sys = NULL;
    JobSystemConfig cfg = {
        .worker_count = TEST_JOB_WORKER_COUNT,
        .queue_capacity = TEST_JOB_QUEUE_CAPACITY
    };
    (void)user_data;

    EngineResult res = job_system_create(failing_alloc, &cfg, &sys);
    if (engine_result_is_error(res)) {
        return res;
    }
    job_system_destroy(&sys);
    return ENGINE_RESULT_OK;
}

static void test_submit_and_dispatch(TestCaseContext *ctx)
{
    JobSystem *sys = NULL;
    JobSystemConfig cfg = {
        .worker_count = TEST_JOB_WORKER_COUNT,
        .queue_capacity = TEST_JOB_QUEUE_CAPACITY
    };
    TestJobPayload payload = {0};
    JobHandle single_handle = {0};
    JobHandle dispatch_handle = {0};
    bool did_work = false;

    TEST_CHECK_OK(ctx, job_system_create(ctx->allocator, &cfg, &sys));
    TEST_CHECK_NOT_NULL(ctx, sys);
    TEST_CHECK_U32_EQ(ctx, job_system_get_worker_count(sys), TEST_JOB_WORKER_COUNT);
    TEST_CHECK_SIZE_EQ(ctx, job_system_get_pending_count(sys), SIZE_ZERO);

    TEST_CHECK_OK(ctx, job_system_submit(sys, test_single_job_fn, &payload, &single_handle));
    TEST_CHECK_FALSE(ctx, job_system_is_complete(sys, single_handle));
    TEST_CHECK_SIZE_EQ(ctx, job_system_get_pending_count(sys), SIZE_ONE);

    TEST_CHECK_OK(ctx, job_system_step_worker(sys, U32_ZERO, &did_work));
    TEST_CHECK_TRUE(ctx, did_work);
    TEST_CHECK_TRUE(ctx, job_system_is_complete(sys, single_handle));
    TEST_CHECK_U32_EQ(ctx, payload.accumulator, TEST_JOB_SINGLE_DELTA);

    payload.accumulator = U32_ZERO;
    TEST_CHECK_OK(
        ctx,
        job_system_dispatch(
            sys,
            TEST_JOB_DISPATCH_TOTAL,
            TEST_JOB_DISPATCH_GROUP_SIZE,
            test_dispatch_job_fn,
            &payload,
            &dispatch_handle));
    TEST_CHECK_U32_EQ(ctx, dispatch_handle.group_count, TEST_JOB_EXPECTED_GROUPS);
    TEST_CHECK_SIZE_EQ(ctx, job_system_get_pending_count(sys), (size_t)TEST_JOB_EXPECTED_GROUPS);

    TEST_CHECK_OK(ctx, job_system_wait_idle(sys));
    TEST_CHECK_TRUE(ctx, job_system_is_complete(sys, dispatch_handle));
    TEST_CHECK_U32_EQ(ctx, payload.accumulator, TEST_JOB_EXPECTED_SUM);
    TEST_CHECK_SIZE_EQ(ctx, job_system_get_pending_count(sys), SIZE_ZERO);
    TEST_CHECK_TRUE(ctx, job_system_get_completed_count(sys) > U64_ZERO);
    TEST_CHECK_TRUE(ctx, job_system_get_worker_executed_count(sys, U32_ZERO) > U64_ZERO);

    job_system_destroy(&sys);
    TEST_CHECK_NULL(ctx, sys);
}

static void test_guards_capacity_and_oom(TestCaseContext *ctx)
{
    JobSystem *sys = NULL;
    JobSystemConfig bad_cfg = { .worker_count = U32_ZERO, .queue_capacity = TEST_JOB_SMALL_CAPACITY };
    JobSystemConfig small_cfg = { .worker_count = U32_ONE, .queue_capacity = TEST_JOB_SMALL_CAPACITY };
    TestJobPayload payload = {0};

    TEST_CHECK_RESULT(ctx, job_system_create(NULL, &small_cfg, &sys), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, job_system_create(ctx->allocator, &bad_cfg, &sys), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, job_system_create(ctx->allocator, &small_cfg, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, job_system_create(ctx->allocator, &small_cfg, &sys));
    TEST_CHECK_RESULT(ctx, job_system_submit(sys, NULL, &payload, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(
        ctx,
        job_system_step_worker(sys, TEST_JOB_INVALID_WORKER, NULL),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, job_system_submit(sys, test_single_job_fn, &payload, NULL));
    TEST_CHECK_OK(ctx, job_system_submit(sys, test_single_job_fn, &payload, NULL));
    TEST_CHECK_RESULT(
        ctx,
        job_system_submit(sys, test_single_job_fn, &payload, NULL),
        ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);
    TEST_CHECK_OK(ctx, job_system_wait_idle(sys));
    job_system_destroy(&sys);

    fixture_memory_run_oom_sweep(ctx, job_system_oom_operation, NULL, FIXTURE_OOM_DEFAULT_MAX_CALLS);
}

static const TestCaseDesc k_job_system_cases[] = {
    {TEST_CASE_JOB_SUBMIT_AND_DISPATCH, test_submit_and_dispatch},
    {TEST_CASE_JOB_GUARDS_CAPACITY_AND_OOM, test_guards_capacity_and_oom}
};

void test_job_system_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_JOB_SYSTEM_SUITE_NAME;
    suite.cases = k_job_system_cases;
    suite.case_count = sizeof(k_job_system_cases) / sizeof(k_job_system_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
