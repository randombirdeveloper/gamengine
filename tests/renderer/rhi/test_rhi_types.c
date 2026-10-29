#include "renderer/rhi/test_rhi_types.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "renderer/rhi/rhi_types.h"
#include "renderer/rhi/test_rhi_types_defs.h"

static void test_rhi_buffer_and_texture_desc(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, rhi_buffer_desc_validate(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    RhiBufferDesc buf_desc = {
        .size_bytes = TEST_RHI_BUFFER_SIZE_VALID,
        .usage_flags = RHI_BUFFER_USAGE_VERTEX
    };
    TEST_CHECK_OK(ctx, rhi_buffer_desc_validate(&buf_desc));

    buf_desc.size_bytes = TEST_RHI_BUFFER_SIZE_ZERO;
    TEST_CHECK_RESULT(ctx, rhi_buffer_desc_validate(&buf_desc), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    buf_desc.size_bytes = TEST_RHI_BUFFER_SIZE_VALID;
    buf_desc.usage_flags = RHI_COUNT_ZERO;
    TEST_CHECK_RESULT(ctx, rhi_buffer_desc_validate(&buf_desc), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, rhi_texture_desc_validate(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    RhiTextureDesc tex_desc = {
        .dimension = RHI_TEXTURE_DIMENSION_2D,
        .format = RHI_TEXTURE_FORMAT_RGBA8_UNORM,
        .width = TEST_RHI_TEX_WIDTH,
        .height = TEST_RHI_TEX_HEIGHT,
        .layer_count = TEST_RHI_TEX_LAYERS,
        .mip_levels = TEST_RHI_TEX_MIPS,
        .sample_count = TEST_RHI_TEX_SAMPLES,
        .usage_flags = RHI_TEXTURE_USAGE_SAMPLING
    };
    TEST_CHECK_OK(ctx, rhi_texture_desc_validate(&tex_desc));

    tex_desc.width = RHI_COUNT_ZERO;
    TEST_CHECK_RESULT(ctx, rhi_texture_desc_validate(&tex_desc), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    tex_desc.width = TEST_RHI_TEX_WIDTH;

    tex_desc.height = RHI_COUNT_ZERO;
    TEST_CHECK_RESULT(ctx, rhi_texture_desc_validate(&tex_desc), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    tex_desc.height = TEST_RHI_TEX_HEIGHT;

    tex_desc.layer_count = RHI_COUNT_ZERO;
    TEST_CHECK_RESULT(ctx, rhi_texture_desc_validate(&tex_desc), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    tex_desc.layer_count = TEST_RHI_TEX_LAYERS;

    tex_desc.mip_levels = RHI_COUNT_ZERO;
    TEST_CHECK_RESULT(ctx, rhi_texture_desc_validate(&tex_desc), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    tex_desc.mip_levels = RHI_MAX_MIP_LEVELS + RHI_COUNT_ONE;
    TEST_CHECK_RESULT(ctx, rhi_texture_desc_validate(&tex_desc), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    tex_desc.mip_levels = TEST_RHI_TEX_MIPS;

    tex_desc.format = RHI_TEXTURE_FORMAT_UNKNOWN;
    TEST_CHECK_RESULT(ctx, rhi_texture_desc_validate(&tex_desc), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    tex_desc.format = RHI_TEXTURE_FORMAT_RGBA8_UNORM;

    tex_desc.usage_flags = RHI_COUNT_ZERO;
    TEST_CHECK_RESULT(ctx, rhi_texture_desc_validate(&tex_desc), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_rhi_sampler_and_shader_desc(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, rhi_sampler_desc_validate(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    RhiSamplerDesc samp_desc = {
        .min_filter = RHI_FILTER_MODE_LINEAR,
        .mag_filter = RHI_FILTER_MODE_LINEAR,
        .mipmap_mode = RHI_FILTER_MODE_NEAREST,
        .address_u = RHI_SAMPLER_ADDRESS_REPEAT,
        .address_v = RHI_SAMPLER_ADDRESS_REPEAT,
        .address_w = RHI_SAMPLER_ADDRESS_REPEAT,
        .max_anisotropy = TEST_RHI_ANISOTROPY_VALID
    };
    TEST_CHECK_OK(ctx, rhi_sampler_desc_validate(&samp_desc));

    samp_desc.max_anisotropy = TEST_RHI_ANISOTROPY_INVALID;
    TEST_CHECK_RESULT(ctx, rhi_sampler_desc_validate(&samp_desc), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, rhi_shader_desc_validate(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    uint8_t dummy_bc[TEST_RHI_BYTECODE_SIZE] = {0};
    RhiShaderDesc sh_desc = {
        .stage = RHI_SHADER_STAGE_VERTEX,
        .format = RHI_SHADER_FORMAT_SPIRV,
        .bytecode = dummy_bc,
        .bytecode_size = sizeof(dummy_bc),
        .entrypoint = TEST_RHI_ENTRYPOINT_MAIN
    };
    TEST_CHECK_OK(ctx, rhi_shader_desc_validate(&sh_desc));

    sh_desc.bytecode = NULL;
    TEST_CHECK_RESULT(ctx, rhi_shader_desc_validate(&sh_desc), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    sh_desc.bytecode = dummy_bc;

    sh_desc.bytecode_size = RHI_COUNT_ZERO;
    TEST_CHECK_RESULT(ctx, rhi_shader_desc_validate(&sh_desc), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    sh_desc.bytecode_size = sizeof(dummy_bc);

    sh_desc.entrypoint = NULL;
    TEST_CHECK_RESULT(ctx, rhi_shader_desc_validate(&sh_desc), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_rhi_pipeline_and_render_pass_desc(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, rhi_vertex_layout_desc_validate(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    RhiVertexLayoutDesc vlayout = {
        .attribute_count = RHI_COUNT_ONE,
        .attributes[0] = {
            .location = TEST_RHI_SLOT_ZERO,
            .buffer_slot = TEST_RHI_SLOT_ZERO,
            .format = RHI_VERTEX_FORMAT_FLOAT3,
            .offset_bytes = TEST_RHI_OFFSET_ZERO
        },
        .binding_count = RHI_COUNT_ONE,
        .bindings[0] = {
            .slot = TEST_RHI_SLOT_ZERO,
            .stride_bytes = TEST_RHI_STRIDE_THIRTYTWO,
            .step_rate = RHI_VERTEX_STEP_PER_VERTEX
        }
    };
    TEST_CHECK_OK(ctx, rhi_vertex_layout_desc_validate(&vlayout));

    vlayout.attributes[0].buffer_slot = TEST_RHI_SLOT_ONE;
    TEST_CHECK_RESULT(ctx, rhi_vertex_layout_desc_validate(&vlayout), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    vlayout.attributes[0].buffer_slot = TEST_RHI_SLOT_ZERO;

    TEST_CHECK_RESULT(ctx, rhi_pipeline_desc_validate(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    RhiGraphicsPipelineDesc pipe_desc = {
        .shader_vertex = { .slot_index = TEST_RHI_SLOT_ZERO, .generation = TEST_RHI_GEN_VALID },
        .shader_fragment = { .slot_index = TEST_RHI_SLOT_ONE, .generation = TEST_RHI_GEN_VALID },
        .vertex_layout = vlayout,
        .topology = RHI_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
        .attachment_count = RHI_COUNT_ONE
    };
    TEST_CHECK_OK(ctx, rhi_pipeline_desc_validate(&pipe_desc));

    pipe_desc.shader_vertex.generation = TEST_RHI_GEN_ZERO;
    TEST_CHECK_RESULT(ctx, rhi_pipeline_desc_validate(&pipe_desc), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    pipe_desc.shader_vertex.generation = TEST_RHI_GEN_VALID;

    TEST_CHECK_RESULT(ctx, rhi_render_pass_desc_validate(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    RhiRenderPassDesc rp_desc = {
        .color_attachment_count = RHI_COUNT_ONE,
        .color_attachments[0] = {
            .texture = { .slot_index = TEST_RHI_SLOT_ZERO, .generation = TEST_RHI_GEN_VALID },
            .load_op = RHI_LOAD_OP_CLEAR,
            .store_op = RHI_STORE_OP_STORE
        },
        .has_depth_stencil = false
    };
    TEST_CHECK_OK(ctx, rhi_render_pass_desc_validate(&rp_desc));

    rp_desc.color_attachments[0].texture.generation = TEST_RHI_GEN_ZERO;
    TEST_CHECK_RESULT(ctx, rhi_render_pass_desc_validate(&rp_desc), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_rhi_handles(TestCaseContext *ctx)
{
    RhiBufferHandle bh = RHI_BUFFER_HANDLE_INVALID;
    TEST_CHECK_FALSE(ctx, rhi_buffer_handle_is_valid(bh));
    bh.slot_index = TEST_RHI_SLOT_ZERO;
    bh.generation = TEST_RHI_GEN_VALID;
    TEST_CHECK_TRUE(ctx, rhi_buffer_handle_is_valid(bh));

    RhiTextureHandle th = RHI_TEXTURE_HANDLE_INVALID;
    TEST_CHECK_FALSE(ctx, rhi_texture_handle_is_valid(th));
    th.slot_index = TEST_RHI_SLOT_ZERO;
    th.generation = TEST_RHI_GEN_VALID;
    TEST_CHECK_TRUE(ctx, rhi_texture_handle_is_valid(th));

    RhiSamplerHandle smh = RHI_SAMPLER_HANDLE_INVALID;
    TEST_CHECK_FALSE(ctx, rhi_sampler_handle_is_valid(smh));
    smh.slot_index = TEST_RHI_SLOT_ZERO;
    smh.generation = TEST_RHI_GEN_VALID;
    TEST_CHECK_TRUE(ctx, rhi_sampler_handle_is_valid(smh));

    RhiShaderHandle shh = RHI_SHADER_HANDLE_INVALID;
    TEST_CHECK_FALSE(ctx, rhi_shader_handle_is_valid(shh));
    shh.slot_index = TEST_RHI_SLOT_ZERO;
    shh.generation = TEST_RHI_GEN_VALID;
    TEST_CHECK_TRUE(ctx, rhi_shader_handle_is_valid(shh));

    RhiPipelineHandle ph = RHI_PIPELINE_HANDLE_INVALID;
    TEST_CHECK_FALSE(ctx, rhi_pipeline_handle_is_valid(ph));
    ph.slot_index = TEST_RHI_SLOT_ZERO;
    ph.generation = TEST_RHI_GEN_VALID;
    TEST_CHECK_TRUE(ctx, rhi_pipeline_handle_is_valid(ph));
}

static const TestCaseDesc TYPES_TEST_CASES[] = {
    { TEST_RHI_TYPES_CASE_BUFFER_TEX, test_rhi_buffer_and_texture_desc },
    { TEST_RHI_TYPES_CASE_SAMP_SHADER, test_rhi_sampler_and_shader_desc },
    { TEST_RHI_TYPES_CASE_PIPE_RP, test_rhi_pipeline_and_render_pass_desc },
    { TEST_RHI_TYPES_CASE_HANDLES, test_rhi_handles }
};

void test_rhi_types_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_RHI_TYPES_SUITE_NAME;
    suite.cases = TYPES_TEST_CASES;
    suite.case_count = sizeof(TYPES_TEST_CASES) / sizeof(TYPES_TEST_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
