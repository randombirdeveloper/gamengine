#include "renderer/backend_sdl_gpu/test_sdl_gpu_swapchain.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_swapchain.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_swapchain_defs.h"

static void test_sdl_gpu_swapchain_lifecycle(TestCaseContext *ctx)
{
    SdlGpuSwapchain swapchain;
    SdlGpuSwapchainConfig config = {
        .present_mode = SDL_GPU_SWAPCHAIN_MODE_VSYNC,
        .width = TEST_SWAP_WIDTH,
        .height = TEST_SWAP_HEIGHT
    };

    TEST_CHECK_OK(ctx, sdl_gpu_swapchain_init(&swapchain, NULL, NULL, &config));
    TEST_CHECK_U32_EQ(ctx, swapchain.width, TEST_SWAP_WIDTH);
    TEST_CHECK_U32_EQ(ctx, swapchain.height, TEST_SWAP_HEIGHT);
    TEST_CHECK_FALSE(ctx, swapchain.is_claimed);

    TEST_CHECK_OK(ctx, sdl_gpu_swapchain_set_parameters(&swapchain, TEST_SWAP_NEW_WIDTH, TEST_SWAP_NEW_HEIGHT, SDL_GPU_SWAPCHAIN_MODE_IMMEDIATE));
    TEST_CHECK_U32_EQ(ctx, swapchain.width, TEST_SWAP_NEW_WIDTH);
    TEST_CHECK_U32_EQ(ctx, swapchain.height, TEST_SWAP_NEW_HEIGHT);

    SDL_GPUTexture *tex = NULL;
    uint32_t w = SDL_GPU_COUNT_ZERO;
    uint32_t h = SDL_GPU_COUNT_ZERO;
    TEST_CHECK_OK(ctx, sdl_gpu_swapchain_acquire_texture(&swapchain, NULL, &tex, &w, &h));
    TEST_CHECK_U32_EQ(ctx, w, TEST_SWAP_NEW_WIDTH);
    TEST_CHECK_U32_EQ(ctx, h, TEST_SWAP_NEW_HEIGHT);

    TEST_CHECK_OK(ctx, sdl_gpu_swapchain_cleanup(&swapchain));
}

static void test_sdl_gpu_swapchain_guards(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, sdl_gpu_swapchain_init(NULL, NULL, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_swapchain_set_parameters(NULL, TEST_SWAP_WIDTH, TEST_SWAP_HEIGHT, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_swapchain_acquire_texture(NULL, NULL, NULL, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, sdl_gpu_swapchain_cleanup(NULL));
}

static const TestCaseDesc SWAPCHAIN_TEST_CASES[] = {
    { TEST_SDL_GPU_SWAPCHAIN_CASE_LIFECYCLE, test_sdl_gpu_swapchain_lifecycle },
    { TEST_SDL_GPU_SWAPCHAIN_CASE_GUARDS, test_sdl_gpu_swapchain_guards }
};

void test_sdl_gpu_swapchain_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_SDL_GPU_SWAPCHAIN_SUITE_NAME;
    suite.cases = SWAPCHAIN_TEST_CASES;
    suite.case_count = sizeof(SWAPCHAIN_TEST_CASES) / sizeof(SWAPCHAIN_TEST_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
