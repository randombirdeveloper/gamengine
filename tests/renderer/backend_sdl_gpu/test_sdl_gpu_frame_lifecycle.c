#include "renderer/backend_sdl_gpu/test_sdl_gpu_frame_lifecycle.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_frame_lifecycle.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_frame_lifecycle_defs.h"

static void test_sdl_gpu_frame_lifecycle_headless(TestCaseContext *ctx)
{
    SdlGpuFrameLifecycle lc;
    sdl_gpu_frame_lifecycle_init(&lc);
    TEST_CHECK_TRUE(ctx, !lc.is_frame_active);
    TEST_CHECK_U64_EQ(ctx, lc.frame_index, SDL_GPU_FRAME_INDEX_ZERO);

    SdlGpuRetirementQueue retirement;
    sdl_gpu_retirement_init(&retirement);

    RhiFrameInfo info = {0};
    TEST_CHECK_OK(ctx, sdl_gpu_frame_lifecycle_begin(&lc, NULL, NULL, &retirement, &info));
    TEST_CHECK_TRUE(ctx, lc.is_frame_active);
    TEST_CHECK_TRUE(ctx, info.is_renderable);

    RhiFrameInfo query_info = {0};
    TEST_CHECK_OK(ctx, sdl_gpu_frame_lifecycle_get_info(&lc, &query_info));
    TEST_CHECK_U64_EQ(ctx, query_info.frame_index, SDL_GPU_FRAME_INDEX_ZERO);

    TEST_CHECK_RESULT(ctx, sdl_gpu_frame_lifecycle_begin(&lc, NULL, NULL, &retirement, &info), ENGINE_RESULT_ERR_CORRUPT_STATE);

    TEST_CHECK_OK(ctx, sdl_gpu_frame_lifecycle_end(&lc, NULL, NULL, &retirement));
    TEST_CHECK_TRUE(ctx, !lc.is_frame_active);
    TEST_CHECK_U64_EQ(ctx, lc.frame_index, SDL_GPU_FRAME_INDEX_STEP);

    sdl_gpu_frame_lifecycle_cleanup(&lc, NULL);
}

static void test_sdl_gpu_frame_lifecycle_guards(TestCaseContext *ctx)
{
    SdlGpuFrameLifecycle lc;
    sdl_gpu_frame_lifecycle_init(&lc);

    RhiFrameInfo info = {0};
    TEST_CHECK_RESULT(ctx, sdl_gpu_frame_lifecycle_begin(NULL, NULL, NULL, NULL, &info), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_frame_lifecycle_begin(&lc, NULL, NULL, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_frame_lifecycle_get_info(NULL, &info), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_frame_lifecycle_get_info(&lc, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_frame_lifecycle_get_info(&lc, &info), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_frame_lifecycle_end(NULL, NULL, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_frame_lifecycle_end(&lc, NULL, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    sdl_gpu_frame_lifecycle_init(NULL);
    sdl_gpu_frame_lifecycle_cleanup(NULL, NULL);
}

static const TestCaseDesc FLC_TEST_CASES[] = {
    { TEST_FLC_CASE_HEADLESS, test_sdl_gpu_frame_lifecycle_headless },
    { TEST_FLC_CASE_GUARDS, test_sdl_gpu_frame_lifecycle_guards }
};

void test_sdl_gpu_frame_lifecycle_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_FLC_SUITE_NAME;
    suite.cases = FLC_TEST_CASES;
    suite.case_count = sizeof(FLC_TEST_CASES) / sizeof(FLC_TEST_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
