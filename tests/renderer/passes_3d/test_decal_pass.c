#include "renderer/passes_3d/test_decal_pass.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "memory/tracking_allocator.h"
#include "renderer/backend_mock_rhi/mock_rhi_device.h"
#include "renderer/passes_3d/decal_pass.h"
#include "renderer/passes_3d/passes_3d_defs.h"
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

    RhiGraphicsPipelineDesc pdesc = {.topology = RHI_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
    TEST_CHECK_OK(ctx, rhi_device_create_pipeline(&fix->device, &pdesc, &fix->pipeline));

    RhiBufferDesc bdesc = {RHI_BUFFER_USAGE_VERTEX, TEST_DECAL_PASS_BUFFER_SIZE};
    TEST_CHECK_OK(ctx, rhi_device_create_buffer(&fix->device, &bdesc, &fix->vertex_buf));
    RhiBufferDesc ib_desc = {RHI_BUFFER_USAGE_INDEX, TEST_DECAL_PASS_BUFFER_SIZE};
    TEST_CHECK_OK(ctx, rhi_device_create_buffer(&fix->device, &ib_desc, &fix->index_buf));

    RhiTextureDesc tdesc = {RHI_TEXTURE_DIMENSION_2D, RHI_TEXTURE_FORMAT_RGBA8_UNORM, U32_ONE, U32_ONE,
        U32_ONE, U32_ONE, U32_ONE, RHI_TEXTURE_USAGE_SAMPLING};
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&fix->device, &tdesc, &fix->albedo));

    RhiSamplerDesc sdesc = {0};
    TEST_CHECK_OK(ctx, rhi_device_create_sampler(&fix->device, &sdesc, &fix->sampler));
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
    DecalPassInstance instance = {
        .world_position = vec3_create(PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ONE),
        .world_normal = vec3_create(PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ONE),
        .tangent = vec3_create(PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO),
        .bitangent = vec3_create(PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ZERO),
        .local_hit = vec3_create(PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ONE),
        .size = 0.1f,
        .alpha = PASSES_3D_FLOAT_ONE,
        .color = 0xFFFFFFFFU,
        .material_slot = U32_ZERO,
        .receiver_id = U32_ONE,
        .receiver_generation = U32_ONE,
        .session_id = U32_ONE
    };
    DecalPassContext pass_ctx = {
        &fix.device, &fix.commands, fix.pipeline, fix.vertex_buf, fix.index_buf,
        fix.albedo, {fix.albedo, fix.albedo, fix.albedo, fix.albedo},
        {RHI_TEXTURE_HANDLE_INVALID, RHI_TEXTURE_HANDLE_INVALID, RHI_TEXTURE_HANDLE_INVALID, RHI_TEXTURE_HANDLE_INVALID},
        fix.sampler, mat4_identity(), TEST_DECAL_PASS_INDEX_COUNT, TEST_DECAL_PASS_OFFSET
    };
    TEST_CHECK_OK(ctx, decal_pass_record(&pass_ctx, &instance, 1U));
    fixture_teardown(&fix);
    TEST_CHECK_U64_EQ(ctx, (uint64_t)tracking_allocator_active_bytes(&fix.tracker), U64_ZERO);
}

static void test_empty(TestCaseContext *ctx)
{
    TestDecalFixture fix = {0};
    TEST_CHECK_OK(ctx, fixture_setup(ctx, &fix));
    DecalPassContext pass_ctx = {
        &fix.device, &fix.commands, fix.pipeline, fix.vertex_buf, fix.index_buf,
        fix.albedo, {fix.albedo, fix.albedo, fix.albedo, fix.albedo},
        {RHI_TEXTURE_HANDLE_INVALID, RHI_TEXTURE_HANDLE_INVALID, RHI_TEXTURE_HANDLE_INVALID, RHI_TEXTURE_HANDLE_INVALID},
        fix.sampler, mat4_identity(), TEST_DECAL_PASS_INDEX_COUNT, TEST_DECAL_PASS_OFFSET
    };
    TEST_CHECK_OK(ctx, decal_pass_record(&pass_ctx, NULL, 0U));
    fixture_teardown(&fix);
    TEST_CHECK_U64_EQ(ctx, (uint64_t)tracking_allocator_active_bytes(&fix.tracker), U64_ZERO);
}

static void test_invalid(TestCaseContext *ctx)
{
    DecalPassContext pass_ctx = {0};
    DecalPassInstance inst = {0};
    TEST_CHECK_RESULT(ctx, decal_pass_record(NULL, &inst, 1U), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, decal_pass_record(&pass_ctx, NULL, 1U), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_faded(TestCaseContext *ctx)
{
    TestDecalFixture fix = {0};
    TEST_CHECK_OK(ctx, fixture_setup(ctx, &fix));
    DecalPassInstance instance = {
        .world_position = vec3_create(PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ONE),
        .world_normal = vec3_create(PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ONE),
        .tangent = vec3_create(PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO),
        .bitangent = vec3_create(PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ZERO),
        .local_hit = vec3_create(PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ONE),
        .size = 0.1f,
        .alpha = PASSES_3D_FLOAT_ZERO,
        .color = 0xFFFFFFFFU,
        .material_slot = U32_ZERO,
        .receiver_id = U32_ONE,
        .receiver_generation = U32_ONE,
        .session_id = U32_ONE
    };
    DecalPassContext pass_ctx = {
        &fix.device, &fix.commands, fix.pipeline, fix.vertex_buf, fix.index_buf,
        fix.albedo, {fix.albedo, fix.albedo, fix.albedo, fix.albedo},
        {RHI_TEXTURE_HANDLE_INVALID, RHI_TEXTURE_HANDLE_INVALID, RHI_TEXTURE_HANDLE_INVALID, RHI_TEXTURE_HANDLE_INVALID},
        fix.sampler, mat4_identity(), TEST_DECAL_PASS_INDEX_COUNT, TEST_DECAL_PASS_OFFSET
    };
    TEST_CHECK_OK(ctx, decal_pass_record(&pass_ctx, &instance, 1U));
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
