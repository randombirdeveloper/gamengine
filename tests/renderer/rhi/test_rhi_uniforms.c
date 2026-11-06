#include "renderer/rhi/test_rhi_uniforms.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "renderer/rhi/rhi_uniforms.h"
#include "renderer/rhi/test_rhi_uniforms_defs.h"

static void test_uniforms(TestCaseContext *context)
{
    RhiCmdList commands = {0};
    uint32_t payload = U32_ONE;
    TEST_CHECK_OK(context, rhi_cmd_list_init(&commands, context->allocator, U32_ONE));
    TEST_CHECK_OK(context, rhi_cmd_push_uniforms(&commands, RHI_SHADER_STAGE_VERTEX, U32_ZERO, &payload, sizeof(payload)));
    payload = U32_ZERO;
    TEST_CHECK_TRUE(context, commands.commands[INDEX_FIRST].as.push_uniforms.data[INDEX_FIRST] != BYTE_ZERO);
    TEST_CHECK_RESULT(context, rhi_cmd_push_uniforms(&commands, RHI_SHADER_STAGE_VERTEX, U32_ZERO, &payload, sizeof(payload)), ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);
    TEST_CHECK_RESULT(context, rhi_cmd_push_uniforms(NULL, RHI_SHADER_STAGE_VERTEX, U32_ZERO, &payload, sizeof(payload)), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, rhi_cmd_push_uniforms(&commands, RHI_SHADER_STAGE_VERTEX, U32_ZERO, NULL, sizeof(payload)), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, rhi_cmd_push_uniforms(&commands, RHI_SHADER_STAGE_VERTEX, U32_ZERO, &payload, RHI_MAX_PUSH_UNIFORM_BYTES + U32_ONE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, rhi_cmd_list_cleanup(&commands));
}

void test_rhi_uniforms_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_RHI_UNIFORMS_CASE, test_uniforms}};
    TestSuiteDesc suite = {TEST_RHI_UNIFORMS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
