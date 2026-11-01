#include "renderer/backend_mock_rhi/test_mock_rhi_resources.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "renderer/backend_mock_rhi/mock_rhi_resources.h"
#include "renderer/backend_mock_rhi/test_mock_rhi_resources_defs.h"

static void test_mock_rhi_resources_buffer_lifecycle(TestCaseContext *ctx)
{
    MockResourcePool pool;
    TEST_CHECK_RESULT(ctx, mock_resource_pool_init(NULL, ctx->allocator), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, mock_resource_pool_init(&pool, ctx->allocator));
    TEST_CHECK_U32_EQ(ctx, mock_resource_pool_active_count(&pool), MOCK_RHI_COUNT_ZERO);

    RhiBufferDesc b_desc = {
        .size_bytes = TEST_MOCK_RES_BUFFER_SIZE,
        .usage_flags = RHI_BUFFER_USAGE_VERTEX
    };
    RhiBufferHandle handle = RHI_BUFFER_HANDLE_INVALID;
    TEST_CHECK_OK(ctx, mock_resource_pool_create_buffer(&pool, &b_desc, &handle));
    TEST_CHECK_TRUE(ctx, rhi_buffer_handle_is_valid(handle));
    TEST_CHECK_U32_EQ(ctx, pool.active_buffer_count, MOCK_RHI_COUNT_ONE);

    uint8_t dummy_data[TEST_MOCK_RES_BUFFER_SIZE + MOCK_RHI_COUNT_ONE] = {0};
    TEST_CHECK_OK(ctx, mock_resource_pool_update_buffer(&pool, handle, TEST_MOCK_RES_OFFSET_ZERO, dummy_data, TEST_MOCK_RES_BUFFER_SIZE));

    RhiBufferHandle stale_handle = handle;
    stale_handle.generation += MOCK_RHI_COUNT_ONE;
    TEST_CHECK_RESULT(ctx, mock_resource_pool_update_buffer(&pool, stale_handle, TEST_MOCK_RES_OFFSET_ZERO, dummy_data, TEST_MOCK_RES_BUFFER_SIZE), ENGINE_RESULT_ERR_STALE_HANDLE);

    TEST_CHECK_RESULT(ctx, mock_resource_pool_update_buffer(&pool, handle, TEST_MOCK_RES_OFFSET_ZERO, dummy_data, TEST_MOCK_RES_BUFFER_SIZE + MOCK_RHI_COUNT_ONE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, mock_resource_pool_destroy_buffer(&pool, handle));
    TEST_CHECK_U32_EQ(ctx, pool.active_buffer_count, MOCK_RHI_COUNT_ZERO);

    TEST_CHECK_RESULT(ctx, mock_resource_pool_destroy_buffer(&pool, handle), ENGINE_RESULT_ERR_STALE_HANDLE);

    TEST_CHECK_OK(ctx, mock_resource_pool_cleanup(&pool));
}

static void test_mock_rhi_resources_other_lifecycle(TestCaseContext *ctx)
{
    MockResourcePool pool;
    TEST_CHECK_OK(ctx, mock_resource_pool_init(&pool, ctx->allocator));

    RhiTextureDesc t_desc = {
        .dimension = RHI_TEXTURE_DIMENSION_2D,
        .format = RHI_TEXTURE_FORMAT_RGBA8_UNORM,
        .width = TEST_MOCK_RES_TEX_SIZE,
        .height = TEST_MOCK_RES_TEX_SIZE,
        .layer_count = MOCK_RHI_COUNT_ONE,
        .mip_levels = MOCK_RHI_COUNT_ONE,
        .sample_count = MOCK_RHI_COUNT_ONE,
        .usage_flags = RHI_TEXTURE_USAGE_SAMPLING
    };
    RhiTextureHandle th = RHI_TEXTURE_HANDLE_INVALID;
    TEST_CHECK_OK(ctx, mock_resource_pool_create_texture(&pool, &t_desc, &th));
    TEST_CHECK_TRUE(ctx, rhi_texture_handle_is_valid(th));

    RhiSamplerDesc smp_desc = { .max_anisotropy = RHI_FLOAT_ONE };
    RhiSamplerHandle smh = RHI_SAMPLER_HANDLE_INVALID;
    TEST_CHECK_OK(ctx, mock_resource_pool_create_sampler(&pool, &smp_desc, &smh));
    TEST_CHECK_TRUE(ctx, rhi_sampler_handle_is_valid(smh));

    RhiShaderDesc sh_desc = { .stage = RHI_SHADER_STAGE_VERTEX };
    RhiShaderHandle shh = RHI_SHADER_HANDLE_INVALID;
    TEST_CHECK_OK(ctx, mock_resource_pool_create_shader(&pool, &sh_desc, &shh));
    TEST_CHECK_TRUE(ctx, rhi_shader_handle_is_valid(shh));

    RhiGraphicsPipelineDesc pipe_desc = {0};
    RhiPipelineHandle ph = RHI_PIPELINE_HANDLE_INVALID;
    TEST_CHECK_OK(ctx, mock_resource_pool_create_pipeline(&pool, &pipe_desc, &ph));
    TEST_CHECK_TRUE(ctx, rhi_pipeline_handle_is_valid(ph));

    TEST_CHECK_TRUE(ctx, mock_resource_pool_active_count(&pool) >= TEST_MOCK_RES_COUNT_FOUR);

    TEST_CHECK_OK(ctx, mock_resource_pool_destroy_texture(&pool, th));
    TEST_CHECK_OK(ctx, mock_resource_pool_destroy_sampler(&pool, smh));
    TEST_CHECK_OK(ctx, mock_resource_pool_destroy_shader(&pool, shh));
    TEST_CHECK_OK(ctx, mock_resource_pool_destroy_pipeline(&pool, ph));

    TEST_CHECK_U32_EQ(ctx, mock_resource_pool_active_count(&pool), MOCK_RHI_COUNT_ZERO);

    TEST_CHECK_OK(ctx, mock_resource_pool_cleanup(&pool));
}

static const TestCaseDesc MOCK_RES_CASES[] = {
    { TEST_MOCK_RESOURCES_CASE_BUFFER, test_mock_rhi_resources_buffer_lifecycle },
    { TEST_MOCK_RESOURCES_CASE_OTHERS, test_mock_rhi_resources_other_lifecycle }
};

void test_mock_rhi_resources_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_MOCK_RESOURCES_SUITE_NAME;
    suite.cases = MOCK_RES_CASES;
    suite.case_count = sizeof(MOCK_RES_CASES) / sizeof(MOCK_RES_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
