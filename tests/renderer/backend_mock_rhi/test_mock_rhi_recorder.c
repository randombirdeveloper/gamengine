#include "renderer/backend_mock_rhi/test_mock_rhi_recorder.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "renderer/backend_mock_rhi/mock_rhi_recorder.h"
#include "renderer/backend_mock_rhi/test_mock_rhi_recorder_defs.h"

static void test_mock_rhi_recorder_record_and_stats(TestCaseContext *ctx)
{
    MockRhiRecorder rec;
    TEST_CHECK_OK(ctx, mock_rhi_recorder_init(&rec, ctx->allocator, TEST_MOCK_REC_CAP));

    RhiCmdList cmd_list;
    TEST_CHECK_OK(ctx, rhi_cmd_list_init(&cmd_list, ctx->allocator, TEST_MOCK_REC_CAP));

    RhiRenderPassDesc rp_desc = {
        .color_attachment_count = MOCK_RHI_COUNT_ONE,
        .color_attachments[0] = {
            .texture = { .slot_index = TEST_MOCK_REC_SLOT_ZERO, .generation = TEST_MOCK_REC_GEN_VALID },
            .load_op = RHI_LOAD_OP_CLEAR,
            .store_op = RHI_STORE_OP_STORE
        },
        .has_depth_stencil = false
    };
    TEST_CHECK_OK(ctx, rhi_cmd_begin_render_pass(&cmd_list, &rp_desc));

    RhiViewport vp = {
        .x = RHI_FLOAT_ZERO,
        .y = RHI_FLOAT_ZERO,
        .width = (float)TEST_MOCK_REC_SIZE_BYTES,
        .height = (float)TEST_MOCK_REC_SIZE_BYTES,
        .min_depth = RHI_DEFAULT_MIN_DEPTH,
        .max_depth = RHI_DEFAULT_MAX_DEPTH
    };
    TEST_CHECK_OK(ctx, rhi_cmd_set_viewport(&cmd_list, &vp));

    RhiScissorRect sc = {
        .x = (int32_t)TEST_MOCK_REC_SLOT_ZERO,
        .y = (int32_t)TEST_MOCK_REC_SLOT_ZERO,
        .width = TEST_MOCK_REC_SIZE_BYTES,
        .height = TEST_MOCK_REC_SIZE_BYTES
    };
    TEST_CHECK_OK(ctx, rhi_cmd_set_scissor(&cmd_list, &sc));

    RhiPipelineHandle pipe = { .slot_index = TEST_MOCK_REC_SLOT_ZERO, .generation = TEST_MOCK_REC_GEN_VALID };
    TEST_CHECK_OK(ctx, rhi_cmd_bind_pipeline(&cmd_list, pipe));

    RhiBufferHandle buf = { .slot_index = TEST_MOCK_REC_SLOT_ZERO, .generation = TEST_MOCK_REC_GEN_VALID };
    TEST_CHECK_OK(ctx, rhi_cmd_bind_vertex_buffer(&cmd_list, TEST_MOCK_REC_SLOT_ZERO, buf, TEST_MOCK_REC_OFFSET_ZERO));
    TEST_CHECK_OK(ctx, rhi_cmd_bind_index_buffer(&cmd_list, buf, TEST_MOCK_REC_OFFSET_ZERO, RHI_INDEX_16BIT));
    TEST_CHECK_OK(ctx, rhi_cmd_bind_uniform_buffer(&cmd_list, TEST_MOCK_REC_SLOT_ZERO, buf, TEST_MOCK_REC_OFFSET_ZERO, TEST_MOCK_REC_SIZE_BYTES));

    RhiTextureHandle tex = { .slot_index = TEST_MOCK_REC_SLOT_ZERO, .generation = TEST_MOCK_REC_GEN_VALID };
    TEST_CHECK_OK(ctx, rhi_cmd_bind_texture(&cmd_list, TEST_MOCK_REC_SLOT_ZERO, tex));

    RhiSamplerHandle smp = { .slot_index = TEST_MOCK_REC_SLOT_ZERO, .generation = TEST_MOCK_REC_GEN_VALID };
    TEST_CHECK_OK(ctx, rhi_cmd_bind_sampler(&cmd_list, TEST_MOCK_REC_SLOT_ZERO, smp));

    TEST_CHECK_OK(ctx, rhi_cmd_draw(&cmd_list, TEST_MOCK_REC_VERTEX_COUNT, TEST_MOCK_REC_INSTANCE_COUNT, TEST_MOCK_REC_SLOT_ZERO, TEST_MOCK_REC_SLOT_ZERO));
    TEST_CHECK_OK(ctx, rhi_cmd_draw_indexed(&cmd_list, TEST_MOCK_REC_INDEX_COUNT, TEST_MOCK_REC_INSTANCE_COUNT, TEST_MOCK_REC_SLOT_ZERO, (int32_t)TEST_MOCK_REC_SLOT_ZERO, TEST_MOCK_REC_SLOT_ZERO));
    TEST_CHECK_OK(ctx, rhi_cmd_end_render_pass(&cmd_list));

    TEST_CHECK_OK(ctx, mock_rhi_recorder_record_command_list(&rec, &cmd_list));
    TEST_CHECK_U32_EQ(ctx, rec.command_count, cmd_list.command_count);

    MockRhiStats stats;
    TEST_CHECK_OK(ctx, mock_rhi_recorder_get_stats(&rec, &stats));
    TEST_CHECK_U32_EQ(ctx, stats.render_pass_count, MOCK_RHI_COUNT_ONE);
    TEST_CHECK_U32_EQ(ctx, stats.draw_call_count, MOCK_RHI_COUNT_ONE);
    TEST_CHECK_U32_EQ(ctx, stats.draw_indexed_count, MOCK_RHI_COUNT_ONE);
    TEST_CHECK_U32_EQ(ctx, stats.pipeline_bind_count, MOCK_RHI_COUNT_ONE);

    const RhiCommand *first_cmd = NULL;
    TEST_CHECK_OK(ctx, mock_rhi_recorder_get_command(&rec, TEST_MOCK_REC_SLOT_ZERO, &first_cmd));
    TEST_CHECK_NOT_NULL(ctx, first_cmd);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)first_cmd->type, (uint32_t)RHI_CMD_BEGIN_RENDER_PASS);

    TEST_CHECK_OK(ctx, rhi_cmd_list_cleanup(&cmd_list));
    TEST_CHECK_OK(ctx, mock_rhi_recorder_cleanup(&rec));
}

static void test_mock_rhi_recorder_guards_and_reset(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, mock_rhi_recorder_init(NULL, ctx->allocator, TEST_MOCK_REC_CAP), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, mock_rhi_recorder_init(NULL, NULL, TEST_MOCK_REC_CAP), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    MockRhiRecorder rec;
    TEST_CHECK_RESULT(ctx, mock_rhi_recorder_init(&rec, ctx->allocator, MOCK_RHI_COUNT_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, mock_rhi_recorder_init(&rec, ctx->allocator, TEST_MOCK_REC_CAP));
    TEST_CHECK_RESULT(ctx, mock_rhi_recorder_record_command_list(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, mock_rhi_recorder_get_stats(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, mock_rhi_recorder_get_command(NULL, TEST_MOCK_REC_SLOT_ZERO, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    const RhiCommand *cmd = NULL;
    TEST_CHECK_RESULT(ctx, mock_rhi_recorder_get_command(&rec, TEST_MOCK_REC_SLOT_ZERO, &cmd), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    mock_rhi_recorder_reset(&rec);
    TEST_CHECK_U32_EQ(ctx, rec.command_count, MOCK_RHI_COUNT_ZERO);

    TEST_CHECK_OK(ctx, mock_rhi_recorder_cleanup(&rec));
    TEST_CHECK_OK(ctx, mock_rhi_recorder_cleanup(NULL));
}

static const TestCaseDesc RECORDER_CASES[] = {
    { TEST_MOCK_RECORDER_CASE_RECORD, test_mock_rhi_recorder_record_and_stats },
    { TEST_MOCK_RECORDER_CASE_GUARDS, test_mock_rhi_recorder_guards_and_reset }
};

void test_mock_rhi_recorder_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_MOCK_RECORDER_SUITE_NAME;
    suite.cases = RECORDER_CASES;
    suite.case_count = sizeof(RECORDER_CASES) / sizeof(RECORDER_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
