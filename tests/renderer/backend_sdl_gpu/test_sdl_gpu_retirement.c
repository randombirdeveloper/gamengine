#include "renderer/backend_sdl_gpu/test_sdl_gpu_retirement.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_retirement.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_retirement_defs.h"

static void test_sdl_gpu_retirement_lifecycle(TestCaseContext *ctx)
{
    SdlGpuRetirementQueue queue;
    sdl_gpu_retirement_init(&queue);
    TEST_CHECK_U32_EQ(ctx, queue.count, SDL_GPU_RETIRE_COUNT_ZERO);

    int dummy_resource = TEST_RETIRE_DUMMY_PAYLOAD;
    TEST_CHECK_OK(ctx, sdl_gpu_retirement_push(&queue, SDL_GPU_RETIRE_BUFFER, &dummy_resource, NULL));
    TEST_CHECK_U32_EQ(ctx, queue.count, SDL_GPU_RETIRE_COUNT_ONE);

    sdl_gpu_retirement_poll(&queue, NULL);
    TEST_CHECK_U32_EQ(ctx, queue.count, SDL_GPU_RETIRE_COUNT_ZERO);

    TEST_CHECK_OK(ctx, sdl_gpu_retirement_push(&queue, SDL_GPU_RETIRE_TEXTURE, &dummy_resource, NULL));
    sdl_gpu_retirement_flush_all(&queue, NULL);
    TEST_CHECK_U32_EQ(ctx, queue.count, SDL_GPU_RETIRE_COUNT_ZERO);
}

static void test_sdl_gpu_retirement_guards(TestCaseContext *ctx)
{
    SdlGpuRetirementQueue queue;
    sdl_gpu_retirement_init(&queue);

    TEST_CHECK_RESULT(ctx, sdl_gpu_retirement_push(NULL, SDL_GPU_RETIRE_BUFFER, TEST_RETIRE_DUMMY_PTR, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_retirement_push(&queue, SDL_GPU_RETIRE_NONE, TEST_RETIRE_DUMMY_PTR, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_retirement_push(&queue, SDL_GPU_RETIRE_BUFFER, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    sdl_gpu_retirement_attach_fence_to_pending(NULL, NULL);
    sdl_gpu_retirement_attach_fence_to_pending(&queue, NULL);
    sdl_gpu_retirement_poll(NULL, NULL);
    sdl_gpu_retirement_flush_all(NULL, NULL);
    sdl_gpu_retirement_init(NULL);
}

static const TestCaseDesc RETIRE_TEST_CASES[] = {
    { TEST_RETIRE_CASE_LIFECYCLE, test_sdl_gpu_retirement_lifecycle },
    { TEST_RETIRE_CASE_GUARDS, test_sdl_gpu_retirement_guards }
};

void test_sdl_gpu_retirement_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_RETIRE_SUITE_NAME;
    suite.cases = RETIRE_TEST_CASES;
    suite.case_count = sizeof(RETIRE_TEST_CASES) / sizeof(RETIRE_TEST_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
