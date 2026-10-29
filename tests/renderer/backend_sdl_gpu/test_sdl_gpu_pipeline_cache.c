#include "renderer/backend_sdl_gpu/test_sdl_gpu_pipeline_cache.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_pipeline_cache.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_pipeline_cache_defs.h"

static void test_sdl_gpu_pipeline_cache_lifecycle(TestCaseContext *ctx)
{
    SdlGpuPipelineCache cache;
    TEST_CHECK_OK(ctx, sdl_gpu_pipeline_cache_init(&cache, ctx->allocator, NULL));

    uint8_t dummy_bc[TEST_PC_BYTECODE_SIZE] = {0};
    RhiShaderDesc sh_desc = {
        .stage = RHI_SHADER_STAGE_VERTEX,
        .format = RHI_SHADER_FORMAT_SPIRV,
        .bytecode = dummy_bc,
        .bytecode_size = sizeof(dummy_bc),
        .entrypoint = TEST_PC_ENTRYPOINT
    };
    RhiShaderHandle sh = RHI_SHADER_HANDLE_INVALID;
    TEST_CHECK_OK(ctx, sdl_gpu_pipeline_cache_create_shader(&cache, &sh_desc, &sh));
    TEST_CHECK_TRUE(ctx, rhi_shader_handle_is_valid(sh));
    TEST_CHECK_U32_EQ(ctx, cache.active_shader_count, SDL_GPU_COUNT_ONE);

    RhiGraphicsPipelineDesc pipe_desc;
    memset(&pipe_desc, SDL_GPU_BYTE_ZERO, sizeof(pipe_desc));
    pipe_desc.shader_vertex = sh;
    pipe_desc.shader_fragment = sh;
    pipe_desc.topology = RHI_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    RhiPipelineHandle ph = RHI_PIPELINE_HANDLE_INVALID;
    TEST_CHECK_OK(ctx, sdl_gpu_pipeline_cache_create_pipeline(&cache, &pipe_desc, SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, &ph));
    TEST_CHECK_TRUE(ctx, rhi_pipeline_handle_is_valid(ph));
    TEST_CHECK_U32_EQ(ctx, cache.active_pipeline_count, SDL_GPU_COUNT_ONE);

    TEST_CHECK_OK(ctx, sdl_gpu_pipeline_cache_destroy_pipeline(&cache, ph));
    TEST_CHECK_OK(ctx, sdl_gpu_pipeline_cache_destroy_shader(&cache, sh));
    TEST_CHECK_U32_EQ(ctx, cache.active_pipeline_count, SDL_GPU_COUNT_ZERO);
    TEST_CHECK_U32_EQ(ctx, cache.active_shader_count, SDL_GPU_COUNT_ZERO);

    TEST_CHECK_OK(ctx, sdl_gpu_pipeline_cache_cleanup(&cache));
}

static void test_sdl_gpu_pipeline_cache_guards(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, sdl_gpu_pipeline_cache_init(NULL, ctx->allocator, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_pipeline_cache_create_shader(NULL, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_pipeline_cache_create_pipeline(NULL, NULL, SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_pipeline_cache_destroy_shader(NULL, RHI_SHADER_HANDLE_INVALID), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sdl_gpu_pipeline_cache_destroy_pipeline(NULL, RHI_PIPELINE_HANDLE_INVALID), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, sdl_gpu_pipeline_cache_cleanup(NULL));
}

static const TestCaseDesc PIPELINE_CACHE_CASES[] = {
    { TEST_SDL_GPU_PIPELINE_CACHE_CASE_LIFECYCLE, test_sdl_gpu_pipeline_cache_lifecycle },
    { TEST_SDL_GPU_PIPELINE_CACHE_CASE_GUARDS, test_sdl_gpu_pipeline_cache_guards }
};

void test_sdl_gpu_pipeline_cache_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_SDL_GPU_PIPELINE_CACHE_SUITE_NAME;
    suite.cases = PIPELINE_CACHE_CASES;
    suite.case_count = sizeof(PIPELINE_CACHE_CASES) / sizeof(PIPELINE_CACHE_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
