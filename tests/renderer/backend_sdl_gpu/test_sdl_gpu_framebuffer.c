#include "renderer/backend_sdl_gpu/test_sdl_gpu_framebuffer.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_framebuffer.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_framebuffer_defs.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_framebuffer_defs.h"

static EngineResult presenter_lifecycle(Allocator *allocator, void *user_data)
{
    (void)user_data;
    SdlGpuFramebuffer *presenter = NULL;
    EngineResult status = sdl_gpu_framebuffer_create(allocator, NULL, true, &presenter);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    uint32_t pixels[TEST_GPU_FRAMEBUFFER_PIXEL_COUNT] = {TEST_GPU_FRAMEBUFFER_PIXEL};
    status = sdl_gpu_framebuffer_present(presenter, pixels, TEST_GPU_FRAMEBUFFER_DIMENSION, TEST_GPU_FRAMEBUFFER_DIMENSION);
    if (status == ENGINE_RESULT_OK) {
        status = sdl_gpu_framebuffer_present(presenter, pixels, RHI_COUNT_ONE, RHI_COUNT_ONE);
    }
    engine_result_ignore(sdl_gpu_framebuffer_destroy(presenter));
    return status;
}

static void test_present_resize(TestCaseContext *context)
{
    TEST_CHECK_OK(context, presenter_lifecycle(context->allocator, NULL));
}

static void test_guards_oom(TestCaseContext *context)
{
    SdlGpuFramebuffer *presenter = NULL;
    uint32_t pixel = TEST_GPU_FRAMEBUFFER_PIXEL;
    TEST_CHECK_RESULT(context, sdl_gpu_framebuffer_create(NULL, NULL, true, &presenter), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, sdl_gpu_framebuffer_create(context->allocator, NULL, true, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, sdl_gpu_framebuffer_create(context->allocator, NULL, false, &presenter));
    TEST_CHECK_RESULT(context, sdl_gpu_framebuffer_present(NULL, &pixel, RHI_COUNT_ONE, RHI_COUNT_ONE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, sdl_gpu_framebuffer_present(presenter, NULL, RHI_COUNT_ONE, RHI_COUNT_ONE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, sdl_gpu_framebuffer_present(presenter, &pixel, RHI_COUNT_ZERO, RHI_COUNT_ONE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, sdl_gpu_framebuffer_present(presenter, &pixel, RHI_COUNT_ONE, RHI_COUNT_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, sdl_gpu_framebuffer_present(presenter, &pixel, UINT32_MAX, RHI_COUNT_ONE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, sdl_gpu_framebuffer_destroy(presenter));
    TEST_CHECK_RESULT(context, sdl_gpu_framebuffer_destroy(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    fixture_memory_run_oom_sweep(context, presenter_lifecycle, NULL, TEST_GPU_FRAMEBUFFER_OOM_LIMIT);
}

void test_sdl_gpu_framebuffer_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_GPU_FRAMEBUFFER_LIFECYCLE, test_present_resize},
        {TEST_GPU_FRAMEBUFFER_FAILURES, test_guards_oom}
    };
    TestSuiteDesc suite = {TEST_GPU_FRAMEBUFFER_SUITE, cases, sizeof(cases) / sizeof(cases[RHI_INDEX_ZERO])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
