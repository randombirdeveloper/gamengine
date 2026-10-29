#include "renderer/backend_sdl_gpu/test_sdl_gpu_cmd_executor.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_cmd_executor.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_cmd_executor_defs.h"

static void test_sdl_gpu_cmd_executor_lifecycle(TestCaseContext *ctx)
{
    RhiCmdList list;
    TEST_CHECK_OK(ctx, rhi_cmd_list_init(&list, ctx->allocator, TEST_CMD_EXEC_CAPACITY));

    RhiRenderPassDesc pass_desc = {
        .color_attachment_count = TEST_CMD_EXEC_COUNT_ONE,
        .color_attachments[TEST_CMD_EXEC_SLOT_ZERO] = {
            .texture = { .slot_index = TEST_CMD_EXEC_SLOT_ZERO, .generation = TEST_CMD_EXEC_GEN_VALID },
            .load_op = RHI_LOAD_OP_CLEAR,
            .store_op = RHI_STORE_OP_STORE
        },
        .has_depth_stencil = false
    };

    TEST_CHECK_OK(ctx, rhi_cmd_begin_render_pass(&list, &pass_desc));
    TEST_CHECK_OK(ctx, rhi_cmd_draw(&list, TEST_CMD_EXEC_VERTEX_COUNT, TEST_CMD_EXEC_INSTANCE_COUNT, TEST_CMD_EXEC_FIRST_ZERO, TEST_CMD_EXEC_FIRST_ZERO));
    TEST_CHECK_OK(ctx, rhi_cmd_end_render_pass(&list));

    TEST_CHECK_OK(ctx, sdl_gpu_cmd_executor_execute(NULL, NULL, NULL, NULL, &list));

    TEST_CHECK_OK(ctx, rhi_cmd_list_cleanup(&list));
}

static void test_sdl_gpu_cmd_executor_guards(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, sdl_gpu_cmd_executor_execute(NULL, NULL, NULL, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc CMD_EXEC_TEST_CASES[] = {
    { TEST_CMD_EXEC_CASE_LIFECYCLE, test_sdl_gpu_cmd_executor_lifecycle },
    { TEST_CMD_EXEC_CASE_GUARDS, test_sdl_gpu_cmd_executor_guards }
};

void test_sdl_gpu_cmd_executor_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_CMD_EXEC_SUITE_NAME;
    suite.cases = CMD_EXEC_TEST_CASES;
    suite.case_count = sizeof(CMD_EXEC_TEST_CASES) / sizeof(CMD_EXEC_TEST_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
