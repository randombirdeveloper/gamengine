#include "renderer/passes_3d/test_tracer_pass.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "memory/tracking_allocator.h"
#include "renderer/backend_mock_rhi/mock_rhi_device.h"
#include "renderer/passes_3d/test_tracer_pass_defs.h"
#include "renderer/passes_3d/tracer_pass.h"

typedef struct TestTracerFixture {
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
} TestTracerFixture;

static EngineResult fixture_setup(TestCaseContext *ctx, TestTracerFixture *fix)
{
    TEST_CHECK_OK(ctx, tracking_allocator_init(&fix->tracker, ctx->allocator, &fix->allocator));
    TEST_CHECK_OK(ctx, mock_rhi_device_init(&fix->mock_dev, fix->allocator));
    mock_rhi_device_get_rhi_device(&fix->mock_dev, &fix->device);
    TEST_CHECK_OK(ctx, rhi_cmd_list_init(&fix->commands, fix->allocator, TEST_TRACER_PASS_CMD_CAP));
    RhiGraphicsPipelineDesc pipe_desc = {.topology = RHI_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
    TEST_CHECK_OK(ctx, rhi_device_create_pipeline(&fix->device, &pipe_desc, &fix->pipeline));
    RhiBufferDesc vb_desc = {RHI_BUFFER_USAGE_VERTEX, TEST_TRACER_PASS_BUFFER_SIZE};
    TEST_CHECK_OK(ctx, rhi_device_create_buffer(&fix->device, &vb_desc, &fix->vertex_buf));
    RhiBufferDesc ib_desc = {RHI_BUFFER_USAGE_INDEX, TEST_TRACER_PASS_BUFFER_SIZE};
    TEST_CHECK_OK(ctx, rhi_device_create_buffer(&fix->device, &ib_desc, &fix->index_buf));
    RhiTextureDesc tex_desc = {RHI_TEXTURE_DIMENSION_2D, RHI_TEXTURE_FORMAT_RGBA8_UNORM, U32_ONE, U32_ONE,
        U32_ONE, U32_ONE, U32_ONE, RHI_TEXTURE_USAGE_SAMPLING};
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&fix->device, &tex_desc, &fix->albedo));
    RhiSamplerDesc samp_desc = {0};
    TEST_CHECK_OK(ctx, rhi_device_create_sampler(&fix->device, &samp_desc, &fix->sampler));
    return ENGINE_RESULT_OK;
}

static void fixture_teardown(TestTracerFixture *fix)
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
    TestTracerFixture fix = {0};
    TEST_CHECK_OK(ctx, fixture_setup(ctx, &fix));
    TracerLineInstance tracer = {
        .origin = vec3_create(0.0f, 0.0f, TEST_TRACER_PASS_ORIGIN_Z),
        .end_point = vec3_create(0.0f, 0.0f, TEST_TRACER_PASS_TARGET_Z),
        .thickness = 0.025f,
        .alpha = 1.0f,
        .color = 0xFFFFD24DU
    };
    BillboardCubeInstance flash = {
        .position = vec3_create(0.0f, 0.0f, 0.0f),
        .size = TEST_TRACER_PASS_FLASH_SCALE,
        .alpha = 1.0f,
        .color = 0xFFFFEA75U
    };
    BillboardCubeInstance particle = {
        .position = vec3_create(0.0f, 0.0f, 0.0f),
        .size = TEST_TRACER_PASS_PARTICLE_SCALE,
        .alpha = 1.0f,
        .color = 0xFFFF9933U
    };
    TracerPassInstances insts = {
        .tracers = &tracer, .tracer_count = U32_ONE,
        .flashes = &flash, .flash_count = U32_ONE,
        .particles = &particle, .particle_count = U32_ONE
    };
    TracerPassContext pass_ctx = {
        &fix.device, &fix.commands, fix.pipeline, fix.vertex_buf, fix.index_buf,
        fix.albedo, fix.albedo, fix.sampler, mat4_identity(), TEST_TRACER_PASS_INDEX_COUNT,
        vec3_create(0.0f, 0.0f, 0.0f)
    };
    TEST_CHECK_OK(ctx, tracer_pass_record(&pass_ctx, &insts));
    fixture_teardown(&fix);
    TEST_CHECK_U64_EQ(ctx, (uint64_t)tracking_allocator_active_bytes(&fix.tracker), U64_ZERO);
}

static void test_empty(TestCaseContext *ctx)
{
    TestTracerFixture fix = {0};
    TEST_CHECK_OK(ctx, fixture_setup(ctx, &fix));
    TracerPassInstances insts = {0};
    TracerPassContext pass_ctx = {
        &fix.device, &fix.commands, fix.pipeline, fix.vertex_buf, fix.index_buf,
        fix.albedo, fix.albedo, fix.sampler, mat4_identity(), TEST_TRACER_PASS_INDEX_COUNT,
        vec3_create(0.0f, 0.0f, 0.0f)
    };
    TEST_CHECK_OK(ctx, tracer_pass_record(&pass_ctx, &insts));
    fixture_teardown(&fix);
    TEST_CHECK_U64_EQ(ctx, (uint64_t)tracking_allocator_active_bytes(&fix.tracker), U64_ZERO);
}

static void test_zero_length(TestCaseContext *ctx)
{
    TestTracerFixture fix = {0};
    TEST_CHECK_OK(ctx, fixture_setup(ctx, &fix));
    TracerLineInstance tracer = {
        .origin = vec3_create(0.0f, 0.0f, 0.0f),
        .end_point = vec3_create(0.0f, 0.0f, 0.0f),
        .thickness = 0.025f,
        .alpha = 1.0f,
        .color = 0xFFFFD24DU
    };
    TracerPassInstances insts = {.tracers = &tracer, .tracer_count = U32_ONE};
    TracerPassContext pass_ctx = {
        &fix.device, &fix.commands, fix.pipeline, fix.vertex_buf, fix.index_buf,
        fix.albedo, fix.albedo, fix.sampler, mat4_identity(), TEST_TRACER_PASS_INDEX_COUNT,
        vec3_create(0.0f, 0.0f, 0.0f)
    };
    TEST_CHECK_OK(ctx, tracer_pass_record(&pass_ctx, &insts));
    fixture_teardown(&fix);
    TEST_CHECK_U64_EQ(ctx, (uint64_t)tracking_allocator_active_bytes(&fix.tracker), U64_ZERO);
}

static void test_invalid(TestCaseContext *ctx)
{
    TracerPassInstances insts = {0};
    TracerPassContext pass_ctx = {0};
    TEST_CHECK_RESULT(ctx, tracer_pass_record(NULL, &insts), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, tracer_pass_record(&pass_ctx, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

void test_tracer_pass_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_TRACER_PASS_CASE_RECORD, test_record},
        {TEST_TRACER_PASS_CASE_EMPTY, test_empty},
        {TEST_TRACER_PASS_CASE_ZERO_LEN, test_zero_length},
        {TEST_TRACER_PASS_CASE_INVALID, test_invalid}
    };
    TestSuiteDesc suite = {TEST_TRACER_PASS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
