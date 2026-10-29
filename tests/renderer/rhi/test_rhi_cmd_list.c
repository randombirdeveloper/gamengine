#include "renderer/rhi/test_rhi_cmd_list.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "renderer/rhi/rhi_cmd_list.h"
#include "renderer/rhi/test_rhi_cmd_list_defs.h"

static void test_rhi_cmd_list_lifecycle_and_guards(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, rhi_cmd_list_init(NULL, ctx->allocator, TEST_CMD_INITIAL_CAP), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, rhi_cmd_list_init(NULL, NULL, TEST_CMD_INITIAL_CAP), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    RhiCmdList list;
    TEST_CHECK_RESULT(ctx, rhi_cmd_list_init(&list, ctx->allocator, RHI_COUNT_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, rhi_cmd_list_init(&list, ctx->allocator, TEST_CMD_INITIAL_CAP));
    TEST_CHECK_U32_EQ(ctx, list.command_count, RHI_COUNT_ZERO);
    TEST_CHECK_U32_EQ(ctx, list.capacity, TEST_CMD_INITIAL_CAP);
    TEST_CHECK_FALSE(ctx, list.in_render_pass);

    rhi_cmd_list_reset(&list);
    TEST_CHECK_U32_EQ(ctx, list.command_count, RHI_COUNT_ZERO);

    TEST_CHECK_OK(ctx, rhi_cmd_list_cleanup(&list));
    TEST_CHECK_NULL(ctx, list.commands);
    TEST_CHECK_OK(ctx, rhi_cmd_list_cleanup(NULL));
}

static void test_rhi_cmd_list_render_pass_state(TestCaseContext *ctx)
{
    RhiCmdList list;
    TEST_CHECK_OK(ctx, rhi_cmd_list_init(&list, ctx->allocator, TEST_CMD_INITIAL_CAP));

    TEST_CHECK_RESULT(ctx, rhi_cmd_end_render_pass(&list), ENGINE_RESULT_ERR_CORRUPT_STATE);

    RhiRenderPassDesc rp_desc = {
        .color_attachment_count = RHI_COUNT_ONE,
        .color_attachments[0] = {
            .texture = { .slot_index = TEST_CMD_SLOT_ZERO, .generation = TEST_CMD_GEN_VALID },
            .load_op = RHI_LOAD_OP_CLEAR,
            .store_op = RHI_STORE_OP_STORE
        },
        .has_depth_stencil = false
    };

    TEST_CHECK_OK(ctx, rhi_cmd_begin_render_pass(&list, &rp_desc));
    TEST_CHECK_TRUE(ctx, list.in_render_pass);
    TEST_CHECK_U32_EQ(ctx, list.command_count, RHI_COUNT_ONE);

    TEST_CHECK_RESULT(ctx, rhi_cmd_begin_render_pass(&list, &rp_desc), ENGINE_RESULT_ERR_CORRUPT_STATE);

    TEST_CHECK_OK(ctx, rhi_cmd_end_render_pass(&list));
    TEST_CHECK_FALSE(ctx, list.in_render_pass);
    TEST_CHECK_U32_EQ(ctx, list.command_count, TEST_CMD_COUNT_TWO);

    TEST_CHECK_OK(ctx, rhi_cmd_list_cleanup(&list));
}

static void test_rhi_cmd_list_record_and_grow(TestCaseContext *ctx)
{
    RhiCmdList list;
    TEST_CHECK_OK(ctx, rhi_cmd_list_init(&list, ctx->allocator, TEST_CMD_INITIAL_CAP));

    RhiViewport vp = {
        .x = RHI_FLOAT_ZERO,
        .y = RHI_FLOAT_ZERO,
        .width = (float)TEST_CMD_SIZE_BYTES,
        .height = (float)TEST_CMD_SIZE_BYTES,
        .min_depth = RHI_DEFAULT_MIN_DEPTH,
        .max_depth = RHI_DEFAULT_MAX_DEPTH
    };
    TEST_CHECK_OK(ctx, rhi_cmd_set_viewport(&list, &vp));

    RhiScissorRect sc = {
        .x = (int32_t)TEST_CMD_SLOT_ZERO,
        .y = (int32_t)TEST_CMD_SLOT_ZERO,
        .width = TEST_CMD_SIZE_BYTES,
        .height = TEST_CMD_SIZE_BYTES
    };
    TEST_CHECK_OK(ctx, rhi_cmd_set_scissor(&list, &sc));

    RhiPipelineHandle pipe = { .slot_index = TEST_CMD_SLOT_ZERO, .generation = TEST_CMD_GEN_VALID };
    TEST_CHECK_OK(ctx, rhi_cmd_bind_pipeline(&list, pipe));

    RhiBufferHandle buf = { .slot_index = TEST_CMD_SLOT_ZERO, .generation = TEST_CMD_GEN_VALID };
    TEST_CHECK_OK(ctx, rhi_cmd_bind_vertex_buffer(&list, TEST_CMD_SLOT_ZERO, buf, TEST_CMD_OFFSET_ZERO));
    TEST_CHECK_OK(ctx, rhi_cmd_bind_index_buffer(&list, buf, TEST_CMD_OFFSET_ZERO, RHI_INDEX_16BIT));
    TEST_CHECK_OK(ctx, rhi_cmd_bind_uniform_buffer(&list, TEST_CMD_SLOT_ZERO, buf, TEST_CMD_OFFSET_ZERO, TEST_CMD_SIZE_BYTES));

    RhiTextureHandle tex = { .slot_index = TEST_CMD_SLOT_ZERO, .generation = TEST_CMD_GEN_VALID };
    TEST_CHECK_OK(ctx, rhi_cmd_bind_texture(&list, TEST_CMD_SLOT_ZERO, tex));

    RhiSamplerHandle smp = { .slot_index = TEST_CMD_SLOT_ZERO, .generation = TEST_CMD_GEN_VALID };
    TEST_CHECK_OK(ctx, rhi_cmd_bind_sampler(&list, TEST_CMD_SLOT_ZERO, smp));

    TEST_CHECK_OK(ctx, rhi_cmd_draw(&list, TEST_CMD_VERTEX_COUNT, TEST_CMD_INSTANCE_COUNT, TEST_CMD_SLOT_ZERO, TEST_CMD_SLOT_ZERO));
    TEST_CHECK_OK(ctx, rhi_cmd_draw_indexed(&list, TEST_CMD_INDEX_COUNT, TEST_CMD_INSTANCE_COUNT, TEST_CMD_SLOT_ZERO, (int32_t)TEST_CMD_SLOT_ZERO, TEST_CMD_SLOT_ZERO));

    TEST_CHECK_TRUE(ctx, list.command_count >= TEST_CMD_GROW_COUNT);
    TEST_CHECK_TRUE(ctx, list.capacity > TEST_CMD_INITIAL_CAP);

    TEST_CHECK_OK(ctx, rhi_cmd_list_cleanup(&list));
}

static const TestCaseDesc CMD_LIST_TEST_CASES[] = {
    { TEST_RHI_CMD_LIST_CASE_LIFECYCLE, test_rhi_cmd_list_lifecycle_and_guards },
    { TEST_RHI_CMD_LIST_CASE_RENDER_PASS, test_rhi_cmd_list_render_pass_state },
    { TEST_RHI_CMD_LIST_CASE_RECORD_GROW, test_rhi_cmd_list_record_and_grow }
};

void test_rhi_cmd_list_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_RHI_CMD_LIST_SUITE_NAME;
    suite.cases = CMD_LIST_TEST_CASES;
    suite.case_count = sizeof(CMD_LIST_TEST_CASES) / sizeof(CMD_LIST_TEST_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
