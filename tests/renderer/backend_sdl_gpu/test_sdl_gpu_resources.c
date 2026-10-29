#include "renderer/backend_sdl_gpu/test_sdl_gpu_resources.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_resources.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_resources_defs.h"

static void test_sdl_gpu_resources_lifecycle(TestCaseContext *ctx)
{
    SdlGpuResources res;
    TEST_CHECK_OK(ctx, sdl_gpu_resources_init(&res, ctx->allocator, NULL));

    RhiBufferDesc b_desc = {
        .size_bytes = TEST_RES_BUF_SIZE,
        .usage_flags = RHI_BUFFER_USAGE_VERTEX
    };
    RhiBufferHandle bh = RHI_BUFFER_HANDLE_INVALID;
    TEST_CHECK_OK(ctx, sdl_gpu_resources_create_buffer(&res, &b_desc, &bh));
    TEST_CHECK_TRUE(ctx, rhi_buffer_handle_is_valid(bh));
    TEST_CHECK_U32_EQ(ctx, res.active_buffer_count, SDL_GPU_COUNT_ONE);

    RhiTextureDesc t_desc = {
        .dimension = RHI_TEXTURE_DIMENSION_2D,
        .format = RHI_TEXTURE_FORMAT_RGBA8_UNORM,
        .width = TEST_RES_TEX_SIZE,
        .height = TEST_RES_TEX_SIZE,
        .layer_count = SDL_GPU_COUNT_ONE,
        .mip_levels = SDL_GPU_COUNT_ONE,
        .sample_count = SDL_GPU_COUNT_ONE,
        .usage_flags = RHI_TEXTURE_USAGE_SAMPLING
    };
    RhiTextureHandle th = RHI_TEXTURE_HANDLE_INVALID;
    TEST_CHECK_OK(ctx, sdl_gpu_resources_create_texture(&res, &t_desc, &th));
    TEST_CHECK_TRUE(ctx, rhi_texture_handle_is_valid(th));

    RhiSamplerDesc smp_desc = { .max_anisotropy = RHI_FLOAT_ONE };
    RhiSamplerHandle smh = RHI_SAMPLER_HANDLE_INVALID;
    TEST_CHECK_OK(ctx, sdl_gpu_resources_create_sampler(&res, &smp_desc, &smh));
    TEST_CHECK_TRUE(ctx, rhi_sampler_handle_is_valid(smh));

    TEST_CHECK_OK(ctx, sdl_gpu_resources_destroy_buffer(&res, bh));
    TEST_CHECK_OK(ctx, sdl_gpu_resources_destroy_texture(&res, th));
    TEST_CHECK_OK(ctx, sdl_gpu_resources_destroy_sampler(&res, smh));

    TEST_CHECK_OK(ctx, sdl_gpu_resources_cleanup(&res));
}

static void test_sdl_gpu_resources_guards(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, sdl_gpu_resources_init(NULL, ctx->allocator, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_resources_create_buffer(NULL, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_resources_create_texture(NULL, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_resources_create_sampler(NULL, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_resources_destroy_buffer(NULL, RHI_BUFFER_HANDLE_INVALID), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_resources_destroy_texture(NULL, RHI_TEXTURE_HANDLE_INVALID), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_resources_destroy_sampler(NULL, RHI_SAMPLER_HANDLE_INVALID), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, sdl_gpu_resources_cleanup(NULL));
}

static const TestCaseDesc RESOURCES_TEST_CASES[] = {
    { TEST_SDL_GPU_RESOURCES_CASE_LIFECYCLE, test_sdl_gpu_resources_lifecycle },
    { TEST_SDL_GPU_RESOURCES_CASE_GUARDS, test_sdl_gpu_resources_guards }
};

void test_sdl_gpu_resources_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_SDL_GPU_RESOURCES_SUITE_NAME;
    suite.cases = RESOURCES_TEST_CASES;
    suite.case_count = sizeof(RESOURCES_TEST_CASES) / sizeof(RESOURCES_TEST_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
