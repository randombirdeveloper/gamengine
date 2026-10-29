#include "renderer/backend_sdl_gpu/test_sdl_gpu_transfer.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_transfer.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_transfer_defs.h"

static void test_sdl_gpu_transfer_guards_fn(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, sdl_gpu_transfer_buffer_upload(NULL, NULL, TEST_TRANSFER_OFFSET_ZERO, NULL, TEST_TRANSFER_OFFSET_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_transfer_texture_upload(NULL, NULL, TEST_TRANSFER_MIP_ZERO, TEST_TRANSFER_LAYER_ZERO, TEST_TRANSFER_POS_ZERO, TEST_TRANSFER_POS_ZERO, TEST_TRANSFER_OFFSET_ZERO, TEST_TRANSFER_OFFSET_ZERO, NULL, TEST_TRANSFER_OFFSET_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_sdl_gpu_transfer_mock_fn(TestCaseContext *ctx)
{
    uint8_t buffer_data[TEST_TRANSFER_BYTES_FOUR] = {0};
    SDL_GPUBuffer *fake_buffer = (SDL_GPUBuffer *)(uintptr_t)TEST_TRANSFER_BYTES_FOUR;
    TEST_CHECK_OK(ctx, sdl_gpu_transfer_buffer_upload(NULL, fake_buffer, TEST_TRANSFER_OFFSET_ZERO, buffer_data, sizeof(buffer_data)));

    uint8_t tex_data[TEST_TRANSFER_PITCH_EIGHT] = {0};
    SDL_GPUTexture *fake_tex = (SDL_GPUTexture *)(uintptr_t)TEST_TRANSFER_DIM_TWO;
    TEST_CHECK_OK(ctx, sdl_gpu_transfer_texture_upload(NULL, fake_tex, TEST_TRANSFER_MIP_ZERO, TEST_TRANSFER_LAYER_ZERO, TEST_TRANSFER_POS_ZERO, TEST_TRANSFER_POS_ZERO, TEST_TRANSFER_DIM_TWO, TEST_TRANSFER_DIM_TWO, tex_data, sizeof(tex_data)));
}

static const TestCaseDesc TRANSFER_CASES[] = {
    { TEST_TRANSFER_CASE_BUFFER, test_sdl_gpu_transfer_guards_fn },
    { TEST_TRANSFER_CASE_TEXTURE, test_sdl_gpu_transfer_mock_fn }
};

void test_sdl_gpu_transfer_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_TRANSFER_SUITE_NAME;
    suite.cases = TRANSFER_CASES;
    suite.case_count = sizeof(TRANSFER_CASES) / sizeof(TRANSFER_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
