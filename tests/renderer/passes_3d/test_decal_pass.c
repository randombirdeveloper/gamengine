#include "renderer/passes_3d/test_decal_pass.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_defs.h"
#include "game/fps_impact_pool.h"
#include "game/fps_surface_query.h"
#include "memory/tracking_allocator.h"
#include "renderer/backend_mock_rhi/mock_rhi_device.h"
#include "renderer/passes_3d/decal_pass.h"
#include "renderer/passes_3d/test_decal_pass_defs.h"

typedef struct TestDecalFixture {
    TrackingAllocator tracker;
    Allocator *allocator;
    MockRhiDevice mock_dev;
    RhiDevice device;
    RhiCmdList commands;
    RhiPipelineHandle pipeline;
    RhiBufferHandle vertex_buf;
    RhiBufferHandle index_buf;
    RhiTextureHandle albedo;
    RhiSamplerHandle sampler;
} TestDecalFixture;

static EngineResult fixture_setup(TestCaseContext *ctx, TestDecalFixture *fix)
{
    TEST_CHECK_OK(ctx, tracking_allocator_init(&fix->tracker, ctx->allocator, &fix->allocator));
    TEST_CHECK_OK(ctx, mock_rhi_device_init(&fix->mock_dev, fix->allocator));
    mock_rhi_device_get_rhi_device(&fix->mock_dev, &fix->device);
    TEST_CHECK_OK(ctx, rhi_cmd_list_init(&fix->commands, fix->allocator, TEST_DECAL_PASS_CMD_CAP));
    RhiGraphicsPipelineDesc pipe_desc = {.topology = RHI_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
    TEST_CHECK_OK(ctx, rhi_device_create_pipeline(&fix->device, &pipe_desc, &fix->pipeline));
    RhiBufferDesc vb_desc = {RHI_BUFFER_USAGE_VERTEX, TEST_DECAL_PASS_BUFFER_SIZE};
    TEST_CHECK_OK(ctx, rhi_device_create_buffer(&fix->device, &vb_desc, &fix->vertex_buf));
    RhiBufferDesc ib_desc = {RHI_BUFFER_USAGE_INDEX, TEST_DECAL_PASS_BUFFER_SIZE};
    TEST_CHECK_OK(ctx, rhi_device_create_buffer(&fix->device, &ib_desc, &fix->index_buf));
    RhiTextureDesc tex_desc = {RHI_TEXTURE_DIMENSION_2D, RHI_TEXTURE_FORMAT_RGBA8_UNORM, U32_ONE, U32_ONE,
        U32_ONE, U32_ONE, U32_ONE, RHI_TEXTURE_USAGE_SAMPLING};
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&fix->device, &tex_desc, &fix->albedo));
    RhiSamplerDesc samp_desc = {0};
    TEST_CHECK_OK(ctx, rhi_device_create_sampler(&fix->device, &samp_desc, &fix->sampler));
    return ENGINE_RESULT_OK;
}

static void fixture_teardown(TestDecalFixture *fix)
{
    engine_result_ignore(rhi_cmd_list_cleanup(&fix->commands));
    engine_result_ignore(rhi_device_destroy_sampler(&fix->device, fix->sampler));
    engine_result_ignore(rhi_device_destroy_texture(&fix->device, fix->albedo));
    engine_result_ignore(rhi_device_destroy_buffer(&fix->device, fix->index_buf));
    engine_result_ignore(rhi_device_destroy_buffer(&fix->device, fix->vertex_buf));
    engine_result_ignore(rhi_device_destroy_pipeline(&fix->device, fix->pipeline));
    engine_result_ignore(mock_rhi_device_cleanup(&fix->mock_dev));
}

static void test_record(TestCaseContext *ctx)
{
    TestDecalFixture fix = {0};
    TEST_CHECK_OK(ctx, fixture_setup(ctx, &fix));
    FpsDecalConfig cfg = {TEST_DECAL_PASS_DECAL_CAP, TEST_DECAL_PASS_LIFETIME, TEST_DECAL_PASS_FADE, TEST_DECAL_PASS_OFFSET};
    FpsImpactPool pool = {0};
    TEST_CHECK_OK(ctx, fps_impact_pool_init(&pool, fix.allocator, &cfg));
    FpsFeedbackEvent ev = {
        .kind = FPS_FEEDBACK_IMPACT, .shot_id = U32_ONE, .material = FPS_MATERIAL_CONCRETE,
        .position = vec3_create(FPS_F32_ONE, FPS_F32_ONE, FPS_F32_ONE),
        .normal = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE)
    };
    TEST_CHECK_OK(ctx, fps_impact_pool_add(&pool, &ev, NULL));
    DecalPassContext pass_ctx = {
        &fix.device, &fix.commands, fix.pipeline, fix.vertex_buf, fix.index_buf,
        fix.albedo, fix.sampler, mat4_identity(), TEST_DECAL_PASS_INDEX_COUNT, TEST_DECAL_PASS_OFFSET
    };
    TEST_CHECK_OK(ctx, decal_pass_record(&pass_ctx, &pool));
    TEST_CHECK_OK(ctx, fps_impact_pool_destroy(&pool));
    fixture_teardown(&fix);
    TEST_CHECK_U64_EQ(ctx, (uint64_t)tracking_allocator_active_bytes(&fix.tracker), U64_ZERO);
}

static void test_empty(TestCaseContext *ctx)
{
    TestDecalFixture fix = {0};
    TEST_CHECK_OK(ctx, fixture_setup(ctx, &fix));
    FpsDecalConfig cfg = {TEST_DECAL_PASS_DECAL_CAP, TEST_DECAL_PASS_LIFETIME, TEST_DECAL_PASS_FADE, TEST_DECAL_PASS_OFFSET};
    FpsImpactPool pool = {0};
    TEST_CHECK_OK(ctx, fps_impact_pool_init(&pool, fix.allocator, &cfg));
    DecalPassContext pass_ctx = {
        &fix.device, &fix.commands, fix.pipeline, fix.vertex_buf, fix.index_buf,
        fix.albedo, fix.sampler, mat4_identity(), TEST_DECAL_PASS_INDEX_COUNT, TEST_DECAL_PASS_OFFSET
    };
    TEST_CHECK_OK(ctx, decal_pass_record(&pass_ctx, &pool));
    TEST_CHECK_OK(ctx, fps_impact_pool_destroy(&pool));
    fixture_teardown(&fix);
    TEST_CHECK_U64_EQ(ctx, (uint64_t)tracking_allocator_active_bytes(&fix.tracker), U64_ZERO);
}

static void test_invalid(TestCaseContext *ctx)
{
    FpsImpactPool pool = {0};
    DecalPassContext pass_ctx = {0};
    TEST_CHECK_RESULT(ctx, decal_pass_record(NULL, &pool), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, decal_pass_record(&pass_ctx, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_faded(TestCaseContext *ctx)
{
    TestDecalFixture fix = {0};
    TEST_CHECK_OK(ctx, fixture_setup(ctx, &fix));
    FpsDecalConfig cfg = {TEST_DECAL_PASS_DECAL_CAP, TEST_DECAL_PASS_LIFETIME, TEST_DECAL_PASS_FADE, TEST_DECAL_PASS_OFFSET};
    FpsImpactPool pool = {0};
    TEST_CHECK_OK(ctx, fps_impact_pool_init(&pool, fix.allocator, &cfg));
    FpsFeedbackEvent ev = {
        .kind = FPS_FEEDBACK_IMPACT, .shot_id = U32_ONE, .material = FPS_MATERIAL_CONCRETE,
        .position = vec3_create(FPS_F32_ONE, FPS_F32_ONE, FPS_F32_ONE),
        .normal = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE)
    };
    TEST_CHECK_OK(ctx, fps_impact_pool_add(&pool, &ev, NULL));
    pool.entries[INDEX_FIRST].alpha = FPS_F32_ZERO;
    DecalPassContext pass_ctx = {
        &fix.device, &fix.commands, fix.pipeline, fix.vertex_buf, fix.index_buf,
        fix.albedo, fix.sampler, mat4_identity(), TEST_DECAL_PASS_INDEX_COUNT, TEST_DECAL_PASS_OFFSET
    };
    TEST_CHECK_OK(ctx, decal_pass_record(&pass_ctx, &pool));
    TEST_CHECK_OK(ctx, fps_impact_pool_destroy(&pool));
    fixture_teardown(&fix);
    TEST_CHECK_U64_EQ(ctx, (uint64_t)tracking_allocator_active_bytes(&fix.tracker), U64_ZERO);
}

void test_decal_pass_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_DECAL_PASS_CASE_RECORD, test_record},
        {TEST_DECAL_PASS_CASE_EMPTY, test_empty},
        {TEST_DECAL_PASS_CASE_INVALID, test_invalid},
        {TEST_DECAL_PASS_CASE_FADED, test_faded}
    };
    TestSuiteDesc suite = {TEST_DECAL_PASS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
