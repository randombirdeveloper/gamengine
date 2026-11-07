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
    RhiTextureHandle normal_tex;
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

    RhiBufferDesc bdesc = {TEST_DECAL_PASS_BUFFER_SIZE, RHI_BUFFER_USAGE_VERTEX};
    TEST_CHECK_OK(ctx, rhi_device_create_buffer(&fix->device, &bdesc, &fix->vertex_buf));
    RhiBufferDesc ib_desc = {TEST_DECAL_PASS_BUFFER_SIZE, RHI_BUFFER_USAGE_INDEX};
    TEST_CHECK_OK(ctx, rhi_device_create_buffer(&fix->device, &ib_desc, &fix->index_buf));

    RhiTextureDesc tdesc = {RHI_TEXTURE_DIMENSION_2D, RHI_TEXTURE_FORMAT_RGBA8_UNORM, U32_ONE, U32_ONE,
        U32_ONE, U32_ONE, U32_ONE, RHI_TEXTURE_USAGE_SAMPLING};
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&fix->device, &tdesc, &fix->albedo));
    TEST_CHECK_OK(ctx, rhi_device_create_texture(&fix->device, &tdesc, &fix->normal_tex));

    RhiSamplerDesc sdesc = {0};
    TEST_CHECK_OK(ctx, rhi_device_create_sampler(&fix->device, &sdesc, &fix->sampler));
    return ENGINE_RESULT_OK;
}

static void fixture_teardown(TestDecalFixture *fix)
{
    engine_result_ignore(rhi_cmd_list_cleanup(&fix->commands));
    engine_result_ignore(rhi_device_destroy_sampler(&fix->device, fix->sampler));
    engine_result_ignore(rhi_device_destroy_texture(&fix->device, fix->normal_tex));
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
        .size = TEST_DECAL_PASS_SIZE,
        .alpha = PASSES_3D_FLOAT_ONE,
        .color = TEST_DECAL_PASS_WHITE,
        .material_slot = U32_ZERO,
        .receiver_id = U32_ONE,
        .receiver_generation = U32_ONE,
        .session_id = U32_ONE
    };
    DecalPassContext pass_ctx = {
        &fix.device, &fix.commands, fix.pipeline, fix.vertex_buf, fix.index_buf,
        fix.albedo, {fix.albedo, fix.albedo, fix.albedo, fix.albedo},
        {RHI_TEXTURE_HANDLE_INVALID, RHI_TEXTURE_HANDLE_INVALID, RHI_TEXTURE_HANDLE_INVALID, RHI_TEXTURE_HANDLE_INVALID},
        fix.sampler, mat4_identity(), TEST_DECAL_PASS_INDEX_COUNT, TEST_DECAL_PASS_OFFSET,
        NULL, SIZE_ZERO, NULL, SIZE_ZERO, RHI_TEXTURE_HANDLE_INVALID, SIZE_ZERO, SIZE_ZERO
    };
    TEST_CHECK_OK(ctx, decal_pass_record(&pass_ctx, &instance, U32_ONE));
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
        fix.sampler, mat4_identity(), TEST_DECAL_PASS_INDEX_COUNT, TEST_DECAL_PASS_OFFSET,
        NULL, SIZE_ZERO, NULL, SIZE_ZERO, RHI_TEXTURE_HANDLE_INVALID, SIZE_ZERO, SIZE_ZERO
    };
    TEST_CHECK_OK(ctx, decal_pass_record(&pass_ctx, NULL, U32_ZERO));
    fixture_teardown(&fix);
    TEST_CHECK_U64_EQ(ctx, (uint64_t)tracking_allocator_active_bytes(&fix.tracker), U64_ZERO);
}

static void test_invalid(TestCaseContext *ctx)
{
    DecalPassContext pass_ctx = {0};
    DecalPassInstance inst = {0};
    TEST_CHECK_RESULT(ctx, decal_pass_record(NULL, &inst, U32_ONE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, decal_pass_record(&pass_ctx, NULL, U32_ONE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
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
        .size = TEST_DECAL_PASS_SIZE,
        .alpha = PASSES_3D_FLOAT_ZERO,
        .color = TEST_DECAL_PASS_WHITE,
        .material_slot = U32_ZERO,
        .receiver_id = U32_ONE,
        .receiver_generation = U32_ONE,
        .session_id = U32_ONE
    };
    DecalPassContext pass_ctx = {
        &fix.device, &fix.commands, fix.pipeline, fix.vertex_buf, fix.index_buf,
        fix.albedo, {fix.albedo, fix.albedo, fix.albedo, fix.albedo},
        {RHI_TEXTURE_HANDLE_INVALID, RHI_TEXTURE_HANDLE_INVALID, RHI_TEXTURE_HANDLE_INVALID, RHI_TEXTURE_HANDLE_INVALID},
        fix.sampler, mat4_identity(), TEST_DECAL_PASS_INDEX_COUNT, TEST_DECAL_PASS_OFFSET,
        NULL, SIZE_ZERO, NULL, SIZE_ZERO, RHI_TEXTURE_HANDLE_INVALID, SIZE_ZERO, SIZE_ZERO
    };
    TEST_CHECK_OK(ctx, decal_pass_record(&pass_ctx, &instance, U32_ONE));
    fixture_teardown(&fix);
    TEST_CHECK_U64_EQ(ctx, (uint64_t)tracking_allocator_active_bytes(&fix.tracker), U64_ZERO);
}

static void test_dual_sampler_and_clipped_polygon_upload(TestCaseContext *ctx)
{
    TestDecalFixture fix = {0};
    TEST_CHECK_OK(ctx, fixture_setup(ctx, &fix));
    Vertex3D staging_v[DECAL_PASS_MAX_POLY_VERTS] = {0};
    uint32_t staging_i[DECAL_PASS_MAX_POLY_INDICES] = {0};
    DecalPassInstance instance = {
        .world_position = vec3_create(PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO),
        .world_normal = vec3_create(PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ONE),
        .tangent = vec3_create(PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO),
        .bitangent = vec3_create(PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ZERO),
        .size = TEST_DECAL_PASS_SIZE,
        .alpha = PASSES_3D_FLOAT_ONE,
        .color = TEST_DECAL_PASS_WHITE,
        .material_slot = U32_ZERO,
        .vertex_count = TEST_DECAL_PASS_PENTAGON_VERTS
    };
    for (uint32_t k = U32_ZERO; k < TEST_DECAL_PASS_PENTAGON_VERTS; k += U32_ONE) {
        instance.world_vertices[k] = vec3_create((float)k, PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ZERO);
        instance.uvs[k] = vec2_create(TEST_DECAL_PASS_UV_HALF, TEST_DECAL_PASS_UV_HALF);
    }
    DecalPassContext pass_ctx = {
        .device = &fix.device, .commands = &fix.commands, .pipeline = fix.pipeline,
        .vertex_buffer = fix.vertex_buf, .index_buffer = fix.index_buf, .albedo = fix.albedo,
        .material_albedos = {fix.albedo, fix.albedo, fix.albedo, fix.albedo},
        .material_normals = {fix.normal_tex, fix.normal_tex, fix.normal_tex, fix.normal_tex},
        .sampler = fix.sampler, .view_projection = mat4_identity(),
        .index_count = TEST_DECAL_PASS_INDEX_COUNT, .normal_offset = TEST_DECAL_PASS_OFFSET,
        .staging_vertices = staging_v, .staging_vertex_capacity = DECAL_PASS_MAX_POLY_VERTS,
        .staging_indices = staging_i, .staging_index_capacity = DECAL_PASS_MAX_POLY_INDICES,
        .default_normal = fix.albedo
    };
    TEST_CHECK_OK(ctx, decal_pass_record(&pass_ctx, &instance, U32_ONE));
    bool sampler_slot_0 = false, sampler_slot_1 = false;
    bool tex_slot_0 = false, tex_slot_1 = false;
    uint32_t drawn_indices = U32_ZERO;
    for (uint32_t c = U32_ZERO; c < fix.commands.command_count; c += U32_ONE) {
        const RhiCommand *cmd = &fix.commands.commands[c];
        if (cmd->type == RHI_CMD_BIND_SAMPLER && cmd->as.bind_sampler.slot == U32_ZERO) { sampler_slot_0 = true; }
        if (cmd->type == RHI_CMD_BIND_SAMPLER && cmd->as.bind_sampler.slot == U32_ONE) { sampler_slot_1 = true; }
        if (cmd->type == RHI_CMD_BIND_TEXTURE && cmd->as.bind_texture.slot == U32_ZERO) { tex_slot_0 = true; }
        if (cmd->type == RHI_CMD_BIND_TEXTURE && cmd->as.bind_texture.slot == U32_ONE) { tex_slot_1 = true; }
        if (cmd->type == RHI_CMD_DRAW_INDEXED) { drawn_indices = cmd->as.draw_indexed.index_count; }
    }
    TEST_CHECK_TRUE(ctx, sampler_slot_0);
    TEST_CHECK_TRUE(ctx, sampler_slot_1);
    TEST_CHECK_TRUE(ctx, tex_slot_0);
    TEST_CHECK_TRUE(ctx, tex_slot_1);
    TEST_CHECK_U32_EQ(ctx, drawn_indices, TEST_DECAL_PASS_PENTAGON_INDICES);
    TEST_CHECK_FLOAT_NEAR(ctx, staging_v[INDEX_FIRST].position.z, TEST_DECAL_PASS_OFFSET, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, staging_v[INDEX_FIRST].tangent.x, PASSES_3D_FLOAT_ONE, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, staging_v[INDEX_FIRST].uv0.x, TEST_DECAL_PASS_UV_HALF, MATH_EPSILON_F32);
    fixture_teardown(&fix);
    TEST_CHECK_U64_EQ(ctx, (uint64_t)tracking_allocator_active_bytes(&fix.tracker), U64_ZERO);
}

void test_decal_pass_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_DECAL_PASS_CASE_RECORD, test_record},
        {TEST_DECAL_PASS_CASE_EMPTY, test_empty},
        {TEST_DECAL_PASS_CASE_INVALID, test_invalid},
        {TEST_DECAL_PASS_CASE_FADED, test_faded},
        {TEST_DECAL_PASS_CASE_DUAL_SAMPLER, test_dual_sampler_and_clipped_polygon_upload}
    };
    TestSuiteDesc suite = {TEST_DECAL_PASS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
