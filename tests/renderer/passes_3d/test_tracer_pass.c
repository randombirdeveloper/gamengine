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
    RhiPipelineHandle alpha_pipeline;
    RhiBufferHandle vertex_buf;
    RhiBufferHandle index_buf;
    RhiBufferHandle quad_vb;
    RhiBufferHandle quad_ib;
    RhiBufferHandle tracer_vb;
    RhiBufferHandle tracer_ib;
    RhiTextureHandle albedo;
    RhiSamplerHandle sampler;
    Vertex3D staging[TEST_TRACER_PASS_SHOTGUN_PELLETS * TRACER_PASS_VERTICES_PER_RIBBON];
} TestTracerFixture;

static EngineResult fixture_setup(TestCaseContext *ctx, TestTracerFixture *fix)
{
    TEST_CHECK_OK(ctx, tracking_allocator_init(&fix->tracker, ctx->allocator, &fix->allocator));
    TEST_CHECK_OK(ctx, mock_rhi_device_init(&fix->mock_dev, fix->allocator));
    mock_rhi_device_get_rhi_device(&fix->mock_dev, &fix->device);
    TEST_CHECK_OK(ctx, rhi_cmd_list_init(&fix->commands, fix->allocator, TEST_TRACER_PASS_CMD_CAP));
    RhiGraphicsPipelineDesc pipe_desc = {.topology = RHI_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
    TEST_CHECK_OK(ctx, rhi_device_create_pipeline(&fix->device, &pipe_desc, &fix->pipeline));
    TEST_CHECK_OK(ctx, rhi_device_create_pipeline(&fix->device, &pipe_desc, &fix->alpha_pipeline));
    RhiBufferDesc vb_desc = {TEST_TRACER_PASS_BUFFER_SIZE, RHI_BUFFER_USAGE_VERTEX};
    TEST_CHECK_OK(ctx, rhi_device_create_buffer(&fix->device, &vb_desc, &fix->vertex_buf));
    TEST_CHECK_OK(ctx, rhi_device_create_buffer(&fix->device, &vb_desc, &fix->quad_vb));
    TEST_CHECK_OK(ctx, rhi_device_create_buffer(&fix->device, &vb_desc, &fix->tracer_vb));
    RhiBufferDesc ib_desc = {TEST_TRACER_PASS_BUFFER_SIZE, RHI_BUFFER_USAGE_INDEX};
    TEST_CHECK_OK(ctx, rhi_device_create_buffer(&fix->device, &ib_desc, &fix->index_buf));
    TEST_CHECK_OK(ctx, rhi_device_create_buffer(&fix->device, &ib_desc, &fix->quad_ib));
    TEST_CHECK_OK(ctx, rhi_device_create_buffer(&fix->device, &ib_desc, &fix->tracer_ib));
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
    engine_result_ignore(rhi_device_destroy_buffer(&fix->device, fix->tracer_ib));
    engine_result_ignore(rhi_device_destroy_buffer(&fix->device, fix->quad_ib));
    engine_result_ignore(rhi_device_destroy_buffer(&fix->device, fix->index_buf));
    engine_result_ignore(rhi_device_destroy_buffer(&fix->device, fix->tracer_vb));
    engine_result_ignore(rhi_device_destroy_buffer(&fix->device, fix->quad_vb));
    engine_result_ignore(rhi_device_destroy_buffer(&fix->device, fix->vertex_buf));
    engine_result_ignore(rhi_device_destroy_pipeline(&fix->device, fix->alpha_pipeline));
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
        .thickness = 0.025f, .alpha = 1.0f, .color = 0xFFFFD24DU
    };
    BillboardCubeInstance flash = {
        .position = vec3_create(0.0f, 0.0f, 0.0f), .size = TEST_TRACER_PASS_FLASH_SCALE,
        .alpha = 1.0f, .color = 0xFFFFEA75U
    };
    BillboardCubeInstance particle = {
        .position = vec3_create(0.0f, 0.0f, 0.0f), .size = TEST_TRACER_PASS_PARTICLE_SCALE,
        .alpha = 1.0f, .color = 0xFFFF9933U
    };
    TracerPassInstances insts = {
        .tracers = &tracer, .tracer_count = U32_ONE,
        .flashes = &flash, .flash_count = U32_ONE,
        .particles = &particle, .particle_count = U32_ONE
    };
    TracerPassStats stats = {0};
    TracerPassContext pass_ctx = {
        .device = &fix.device, .commands = &fix.commands, .pipeline = fix.pipeline,
        .alpha_pipeline = fix.alpha_pipeline, .vertex_buffer = fix.vertex_buf, .index_buffer = fix.index_buf,
        .quad_vertex_buffer = fix.quad_vb, .quad_index_buffer = fix.quad_ib,
        .tracer_vertex_buffer = fix.tracer_vb, .tracer_index_buffer = fix.tracer_ib,
        .tracer_staging_vertices = fix.staging,
        .tracer_staging_capacity = TEST_TRACER_PASS_SHOTGUN_PELLETS * TRACER_PASS_VERTICES_PER_RIBBON,
        .albedo = fix.albedo, .flash_albedo = fix.albedo, .sampler = fix.sampler,
        .view_projection = mat4_identity(), .index_count = TEST_TRACER_PASS_INDEX_COUNT,
        .quad_index_count = TEST_TRACER_PASS_QUAD_INDICES,
        .camera_position = vec3_create(0.0f, 0.0f, 0.0f), .out_stats = &stats
    };
    TEST_CHECK_OK(ctx, tracer_pass_record(&pass_ctx, &insts));
    TEST_CHECK_U32_EQ(ctx, stats.tracer_draw_count, U32_ONE);
    TEST_CHECK_U32_EQ(ctx, stats.flash_draw_count, U32_ONE);
    TEST_CHECK_U32_EQ(ctx, stats.particle_draw_count, U32_ONE);
    TEST_CHECK_U32_EQ(ctx, stats.total_draw_count, 3U);
    TEST_CHECK_U32_EQ(ctx, stats.upload_count, U32_ONE);
    TEST_CHECK_TRUE(ctx, stats.vertex_upload_bytes > U32_ZERO);
    fixture_teardown(&fix);
    TEST_CHECK_U64_EQ(ctx, (uint64_t)tracking_allocator_active_bytes(&fix.tracker), U64_ZERO);
}

static void test_batch_shotgun(TestCaseContext *ctx)
{
    TestTracerFixture fix = {0};
    TEST_CHECK_OK(ctx, fixture_setup(ctx, &fix));
    TracerLineInstance pellets[TEST_TRACER_PASS_SHOTGUN_PELLETS] = {0};
    for (uint32_t p = U32_ZERO; p < TEST_TRACER_PASS_SHOTGUN_PELLETS; p += U32_ONE) {
        pellets[p].origin = vec3_create(0.0f, 0.0f, TEST_TRACER_PASS_ORIGIN_Z);
        pellets[p].end_point = vec3_create((float)p * 0.1f, (float)p * 0.05f, TEST_TRACER_PASS_TARGET_Z);
        pellets[p].thickness = 0.02f;
        pellets[p].alpha = 1.0f;
        pellets[p].color = 0xFFFFD24DU;
    }
    TracerPassInstances insts = {.tracers = pellets, .tracer_count = TEST_TRACER_PASS_SHOTGUN_PELLETS};
    TracerPassStats stats = {0};
    TracerPassContext pass_ctx = {
        .device = &fix.device, .commands = &fix.commands, .pipeline = fix.pipeline,
        .tracer_vertex_buffer = fix.tracer_vb, .tracer_index_buffer = fix.tracer_ib,
        .tracer_staging_vertices = fix.staging,
        .tracer_staging_capacity = TEST_TRACER_PASS_SHOTGUN_PELLETS * TRACER_PASS_VERTICES_PER_RIBBON,
        .albedo = fix.albedo, .sampler = fix.sampler,
        .view_projection = mat4_identity(), .vertex_buffer = fix.vertex_buf, .index_buffer = fix.index_buf,
        .index_count = TEST_TRACER_PASS_INDEX_COUNT,
        .camera_position = vec3_create(0.0f, 0.0f, 0.0f), .out_stats = &stats
    };
    TEST_CHECK_OK(ctx, tracer_pass_record(&pass_ctx, &insts));
    TEST_CHECK_U32_EQ(ctx, stats.tracer_draw_count, U32_ONE);
    TEST_CHECK_U32_EQ(ctx, stats.total_draw_count, U32_ONE);
    TEST_CHECK_U32_EQ(ctx, stats.upload_count, U32_ONE);
    size_t expected_bytes = TEST_TRACER_PASS_SHOTGUN_PELLETS * TRACER_PASS_VERTICES_PER_RIBBON * sizeof(Vertex3D);
    TEST_CHECK_U32_EQ(ctx, stats.vertex_upload_bytes, (uint32_t)expected_bytes);
    fixture_teardown(&fix);
    TEST_CHECK_U64_EQ(ctx, (uint64_t)tracking_allocator_active_bytes(&fix.tracker), U64_ZERO);
}

static void test_empty(TestCaseContext *ctx)
{
    TestTracerFixture fix = {0};
    TEST_CHECK_OK(ctx, fixture_setup(ctx, &fix));
    TracerPassInstances insts = {0};
    TracerPassStats stats = {0};
    TracerPassContext pass_ctx = {
        .device = &fix.device, .commands = &fix.commands, .pipeline = fix.pipeline,
        .vertex_buffer = fix.vertex_buf, .index_buffer = fix.index_buf,
        .albedo = fix.albedo, .sampler = fix.sampler, .view_projection = mat4_identity(),
        .index_count = TEST_TRACER_PASS_INDEX_COUNT, .camera_position = vec3_create(0.0f, 0.0f, 0.0f),
        .out_stats = &stats
    };
    TEST_CHECK_OK(ctx, tracer_pass_record(&pass_ctx, &insts));
    TEST_CHECK_U32_EQ(ctx, stats.total_draw_count, U32_ZERO);
    fixture_teardown(&fix);
    TEST_CHECK_U64_EQ(ctx, (uint64_t)tracking_allocator_active_bytes(&fix.tracker), U64_ZERO);
}

static void test_zero_length(TestCaseContext *ctx)
{
    TestTracerFixture fix = {0};
    TEST_CHECK_OK(ctx, fixture_setup(ctx, &fix));
    TracerLineInstance tracer = {
        .origin = vec3_create(0.0f, 0.0f, 0.0f), .end_point = vec3_create(0.0f, 0.0f, 0.0f),
        .thickness = 0.025f, .alpha = 1.0f, .color = 0xFFFFD24DU
    };
    TracerPassInstances insts = {.tracers = &tracer, .tracer_count = U32_ONE};
    TracerPassContext pass_ctx = {
        .device = &fix.device, .commands = &fix.commands, .pipeline = fix.pipeline,
        .vertex_buffer = fix.vertex_buf, .index_buffer = fix.index_buf,
        .tracer_vertex_buffer = fix.tracer_vb, .tracer_index_buffer = fix.tracer_ib,
        .tracer_staging_vertices = fix.staging,
        .tracer_staging_capacity = TEST_TRACER_PASS_SHOTGUN_PELLETS * TRACER_PASS_VERTICES_PER_RIBBON,
        .albedo = fix.albedo, .sampler = fix.sampler, .view_projection = mat4_identity(),
        .index_count = TEST_TRACER_PASS_INDEX_COUNT, .camera_position = vec3_create(0.0f, 0.0f, 0.0f)
    };
    TEST_CHECK_OK(ctx, tracer_pass_record(&pass_ctx, &insts));
    fixture_teardown(&fix);
    TEST_CHECK_U64_EQ(ctx, (uint64_t)tracking_allocator_active_bytes(&fix.tracker), U64_ZERO);
}

static void test_quad_and_alpha_split(TestCaseContext *ctx)
{
    TestTracerFixture fix = {0};
    TEST_CHECK_OK(ctx, fixture_setup(ctx, &fix));
    BillboardCubeInstance flash = {
        .position = vec3_create(1.0f, 2.0f, 3.0f), .size = TEST_TRACER_PASS_FLASH_SCALE,
        .alpha = 1.0f, .color = 0xFFFFEA75U
    };
    TracerPassInstances insts = {.flashes = &flash, .flash_count = U32_ONE};
    TracerPassStats stats = {0};
    TracerPassContext pass_ctx = {
        .device = &fix.device, .commands = &fix.commands, .pipeline = fix.pipeline,
        .alpha_pipeline = fix.alpha_pipeline, .quad_vertex_buffer = fix.quad_vb,
        .quad_index_buffer = fix.quad_ib, .quad_index_count = TEST_TRACER_PASS_QUAD_INDICES,
        .albedo = fix.albedo, .flash_albedo = fix.albedo, .sampler = fix.sampler,
        .view_projection = mat4_identity(), .index_count = TEST_TRACER_PASS_INDEX_COUNT,
        .camera_position = vec3_create(0.0f, 0.0f, 0.0f), .out_stats = &stats
    };
    TEST_CHECK_OK(ctx, tracer_pass_record(&pass_ctx, &insts));
    TEST_CHECK_U32_EQ(ctx, stats.flash_draw_count, U32_ONE);
    TEST_CHECK_U32_EQ(ctx, stats.total_draw_count, U32_ONE);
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
        {TEST_TRACER_PASS_CASE_BATCH, test_batch_shotgun},
        {TEST_TRACER_PASS_CASE_EMPTY, test_empty},
        {TEST_TRACER_PASS_CASE_ZERO_LEN, test_zero_length},
        {TEST_TRACER_PASS_CASE_QUAD, test_quad_and_alpha_split},
        {TEST_TRACER_PASS_CASE_INVALID, test_invalid}
    };
    TestSuiteDesc suite = {TEST_TRACER_PASS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
