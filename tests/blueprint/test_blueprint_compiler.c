#include "blueprint/test_blueprint_compiler.h"
#include <string.h>
#include "blueprint/blueprint_compiler.h"
#include "blueprint/blueprint_defs.h"
#include "blueprint/test_blueprint_compiler_defs.h"
#include "framework/test_assertions.h"
#include "framework/test_runner.h"

static void test_blueprint_compiler_empty_graph(TestCaseContext *ctx)
{
    BlueprintGraph graph;
    BlueprintProgram program;
    TEST_CHECK_OK(ctx, blueprint_graph_init(&graph, ctx->allocator));
    TEST_CHECK_OK(ctx, blueprint_program_init(&program, ctx->allocator));

    TEST_CHECK_OK(ctx, blueprint_compiler_compile(&graph, &program));
    TEST_CHECK_U32_EQ(ctx, program.instruction_count, BLUEPRINT_U32_ONE);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)program.instructions[BLUEPRINT_U32_ZERO].opcode, (uint32_t)BLUEPRINT_OP_HALT);

    TEST_CHECK_OK(ctx, blueprint_program_cleanup(&program));
    TEST_CHECK_OK(ctx, blueprint_graph_cleanup(&graph));
}

static void test_blueprint_compiler_sequence(TestCaseContext *ctx)
{
    BlueprintGraph graph;
    BlueprintProgram program;
    TEST_CHECK_OK(ctx, blueprint_graph_init(&graph, ctx->allocator));
    TEST_CHECK_OK(ctx, blueprint_program_init(&program, ctx->allocator));

    uint32_t ev_id = BLUEPRINT_U32_ZERO;
    uint32_t act_id = BLUEPRINT_U32_ZERO;
    TEST_CHECK_OK(ctx, blueprint_graph_add_node(&graph, BLUEPRINT_NODE_KIND_EVENT, BLUEPRINT_U32_ZERO, "OnTick", TEST_COMPILER_POS_ZERO, TEST_COMPILER_POS_ZERO, &ev_id));
    TEST_CHECK_OK(ctx, blueprint_graph_add_node(&graph, BLUEPRINT_NODE_KIND_ACTION, TEST_COMPILER_ACTION_ID, "PlaySound", TEST_COMPILER_POS_ZERO, TEST_COMPILER_POS_ZERO, &act_id));

    BlueprintNode *ev_node = NULL;
    BlueprintNode *act_node = NULL;
    TEST_CHECK_OK(ctx, blueprint_graph_find_node(&graph, ev_id, &ev_node));
    TEST_CHECK_OK(ctx, blueprint_graph_find_node(&graph, act_id, &act_node));

    BlueprintValue dummy;
    memset(&dummy, (int)BLUEPRINT_U32_ZERO, sizeof(BlueprintValue));

    uint32_t p_out = BLUEPRINT_U32_ZERO;
    uint32_t p_in = BLUEPRINT_U32_ZERO;
    TEST_CHECK_OK(ctx, blueprint_node_add_pin(ev_node, "exec", BLUEPRINT_PIN_TYPE_EXEC, BLUEPRINT_PIN_DIR_OUTPUT, dummy, &p_out));
    TEST_CHECK_OK(ctx, blueprint_node_add_pin(act_node, "exec", BLUEPRINT_PIN_TYPE_EXEC, BLUEPRINT_PIN_DIR_INPUT, dummy, &p_in));

    TEST_CHECK_OK(ctx, blueprint_graph_connect(&graph, ev_id, p_out, act_id, p_in));
    TEST_CHECK_OK(ctx, blueprint_compiler_compile(&graph, &program));

    TEST_CHECK_TRUE(ctx, program.instruction_count >= BLUEPRINT_U32_ONE + BLUEPRINT_U32_ONE);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)program.instructions[BLUEPRINT_U32_ZERO].opcode, (uint32_t)BLUEPRINT_OP_NOP);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)program.instructions[BLUEPRINT_U32_ONE].opcode, (uint32_t)BLUEPRINT_OP_CALL_ACTION);

    TEST_CHECK_OK(ctx, blueprint_program_cleanup(&program));
    TEST_CHECK_OK(ctx, blueprint_graph_cleanup(&graph));
}

static void test_blueprint_compiler_variables(TestCaseContext *ctx)
{
    BlueprintGraph graph;
    BlueprintProgram program;
    TEST_CHECK_OK(ctx, blueprint_graph_init(&graph, ctx->allocator));
    TEST_CHECK_OK(ctx, blueprint_program_init(&program, ctx->allocator));

    BlueprintValue var_val;
    memset(&var_val, (int)BLUEPRINT_U32_ZERO, sizeof(BlueprintValue));
    var_val.type = BLUEPRINT_PIN_TYPE_FLOAT;
    var_val.as.val_f32 = TEST_COMPILER_SPEED_VAL;

    uint32_t vidx = BLUEPRINT_U32_ZERO;
    TEST_CHECK_OK(ctx, blueprint_graph_add_variable(&graph, "Speed", BLUEPRINT_PIN_TYPE_FLOAT, var_val, &vidx));

    TEST_CHECK_OK(ctx, blueprint_compiler_compile(&graph, &program));
    TEST_CHECK_U32_EQ(ctx, program.variable_count, BLUEPRINT_U32_ONE);

    TEST_CHECK_OK(ctx, blueprint_program_cleanup(&program));
    TEST_CHECK_OK(ctx, blueprint_graph_cleanup(&graph));
}

static void test_blueprint_compiler_invalid_arguments(TestCaseContext *ctx)
{
    BlueprintGraph graph;
    BlueprintProgram program;
    TEST_CHECK_OK(ctx, blueprint_graph_init(&graph, ctx->allocator));
    TEST_CHECK_OK(ctx, blueprint_program_init(&program, ctx->allocator));

    TEST_CHECK_RESULT(ctx, blueprint_program_init(NULL, ctx->allocator), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, blueprint_program_init(&program, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, blueprint_program_cleanup(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    BlueprintValue dummy;
    memset(&dummy, (int)BLUEPRINT_U32_ZERO, sizeof(BlueprintValue));
    TEST_CHECK_RESULT(ctx, blueprint_program_emit(NULL, BLUEPRINT_OP_NOP, BLUEPRINT_U32_ZERO, BLUEPRINT_U32_ZERO, BLUEPRINT_U32_ZERO, dummy), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, blueprint_compiler_compile(NULL, &program), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, blueprint_compiler_compile(&graph, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, blueprint_program_cleanup(&program));
    TEST_CHECK_OK(ctx, blueprint_graph_cleanup(&graph));
}

static const TestCaseDesc k_bp_compiler_cases[] = {
    {TEST_CASE_BP_COMP_EMPTY, test_blueprint_compiler_empty_graph},
    {TEST_CASE_BP_COMP_SEQ, test_blueprint_compiler_sequence},
    {TEST_CASE_BP_COMP_VARS, test_blueprint_compiler_variables},
    {TEST_CASE_BP_COMP_INVALID, test_blueprint_compiler_invalid_arguments}
};

void test_blueprint_compiler_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite;
    memset(&suite, (int)BLUEPRINT_U32_ZERO, sizeof(TestSuiteDesc));
    suite.suite_name = TEST_BP_COMPILER_SUITE_NAME;
    suite.cases = k_bp_compiler_cases;
    suite.case_count = sizeof(k_bp_compiler_cases) / sizeof(k_bp_compiler_cases[BLUEPRINT_U32_ZERO]);
    test_runner_register_suite(runner, &suite);
}
