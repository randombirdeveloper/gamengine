#include "blueprint/test_blueprint_graph.h"
#include <string.h>
#include "blueprint/blueprint_defs.h"
#include "blueprint/blueprint_graph.h"
#include "blueprint/test_blueprint_graph_defs.h"
#include "framework/test_assertions.h"
#include "framework/test_runner.h"

static void test_blueprint_graph_init_and_nodes(TestCaseContext *ctx)
{
    BlueprintGraph graph;
    TEST_CHECK_OK(ctx, blueprint_graph_init(&graph, ctx->allocator));
    TEST_CHECK_U32_EQ(ctx, graph.node_count, BLUEPRINT_U32_ZERO);

    uint32_t node_a_id = BLUEPRINT_U32_ZERO;
    uint32_t node_b_id = BLUEPRINT_U32_ZERO;
    TEST_CHECK_OK(ctx, blueprint_graph_add_node(&graph, BLUEPRINT_NODE_KIND_EVENT, BLUEPRINT_U32_ZERO, "OnBeginPlay", TEST_BP_GRAPH_POS_A, TEST_BP_GRAPH_POS_A, &node_a_id));
    TEST_CHECK_OK(ctx, blueprint_graph_add_node(&graph, BLUEPRINT_NODE_KIND_ACTION, BLUEPRINT_U32_ZERO, "PrintLog", TEST_BP_GRAPH_POS_B, TEST_BP_GRAPH_POS_B, &node_b_id));
    TEST_CHECK_U32_EQ(ctx, graph.node_count, BLUEPRINT_U32_ONE + BLUEPRINT_U32_ONE);

    BlueprintNode *node_a = NULL;
    TEST_CHECK_OK(ctx, blueprint_graph_find_node(&graph, node_a_id, &node_a));
    TEST_CHECK_TRUE(ctx, node_a != NULL);
    TEST_CHECK_U32_EQ(ctx, node_a->id, node_a_id);

    TEST_CHECK_OK(ctx, blueprint_graph_remove_node(&graph, node_a_id));
    TEST_CHECK_U32_EQ(ctx, graph.node_count, BLUEPRINT_U32_ONE);
    TEST_CHECK_RESULT(ctx, blueprint_graph_find_node(&graph, node_a_id, &node_a), ENGINE_RESULT_ERR_NOT_FOUND);

    TEST_CHECK_OK(ctx, blueprint_graph_cleanup(&graph));
}

static void test_blueprint_graph_connections(TestCaseContext *ctx)
{
    BlueprintGraph graph;
    TEST_CHECK_OK(ctx, blueprint_graph_init(&graph, ctx->allocator));

    uint32_t node_a_id = BLUEPRINT_U32_ZERO;
    uint32_t node_b_id = BLUEPRINT_U32_ZERO;
    TEST_CHECK_OK(ctx, blueprint_graph_add_node(&graph, BLUEPRINT_NODE_KIND_EVENT, BLUEPRINT_U32_ZERO, "Event", TEST_BP_GRAPH_POS_A, TEST_BP_GRAPH_POS_A, &node_a_id));
    TEST_CHECK_OK(ctx, blueprint_graph_add_node(&graph, BLUEPRINT_NODE_KIND_ACTION, BLUEPRINT_U32_ZERO, "Action", TEST_BP_GRAPH_POS_B, TEST_BP_GRAPH_POS_B, &node_b_id));

    BlueprintNode *node_a = NULL;
    BlueprintNode *node_b = NULL;
    TEST_CHECK_OK(ctx, blueprint_graph_find_node(&graph, node_a_id, &node_a));
    TEST_CHECK_OK(ctx, blueprint_graph_find_node(&graph, node_b_id, &node_b));

    BlueprintValue dummy;
    memset(&dummy, (int)BLUEPRINT_U32_ZERO, sizeof(BlueprintValue));

    uint32_t out_pin_a = BLUEPRINT_U32_ZERO;
    uint32_t in_pin_b = BLUEPRINT_U32_ZERO;
    TEST_CHECK_OK(ctx, blueprint_node_add_pin(node_a, "exec_out", BLUEPRINT_PIN_TYPE_EXEC, BLUEPRINT_PIN_DIR_OUTPUT, dummy, &out_pin_a));
    TEST_CHECK_OK(ctx, blueprint_node_add_pin(node_b, "exec_in", BLUEPRINT_PIN_TYPE_EXEC, BLUEPRINT_PIN_DIR_INPUT, dummy, &in_pin_b));

    TEST_CHECK_OK(ctx, blueprint_graph_connect(&graph, node_a_id, out_pin_a, node_b_id, in_pin_b));
    TEST_CHECK_U32_EQ(ctx, graph.connection_count, BLUEPRINT_U32_ONE);
    TEST_CHECK_OK(ctx, blueprint_graph_validate(&graph));

    TEST_CHECK_OK(ctx, blueprint_graph_disconnect(&graph, BLUEPRINT_U32_ZERO));
    TEST_CHECK_U32_EQ(ctx, graph.connection_count, BLUEPRINT_U32_ZERO);

    TEST_CHECK_OK(ctx, blueprint_graph_cleanup(&graph));
}

static void test_blueprint_graph_variables(TestCaseContext *ctx)
{
    BlueprintGraph graph;
    TEST_CHECK_OK(ctx, blueprint_graph_init(&graph, ctx->allocator));

    BlueprintValue initial_val;
    memset(&initial_val, (int)BLUEPRINT_U32_ZERO, sizeof(BlueprintValue));
    initial_val.type = BLUEPRINT_PIN_TYPE_FLOAT;
    initial_val.as.val_f32 = TEST_BP_GRAPH_VAR_SPEED;

    uint32_t var_idx = BLUEPRINT_U32_ZERO;
    TEST_CHECK_OK(ctx, blueprint_graph_add_variable(&graph, TEST_BP_GRAPH_VAR_NAME, BLUEPRINT_PIN_TYPE_FLOAT, initial_val, &var_idx));
    TEST_CHECK_U32_EQ(ctx, var_idx, BLUEPRINT_U32_ZERO);
    TEST_CHECK_U32_EQ(ctx, graph.variable_count, BLUEPRINT_U32_ONE);

    uint32_t found_idx = BLUEPRINT_U32_ZERO;
    TEST_CHECK_OK(ctx, blueprint_graph_find_variable(&graph, TEST_BP_GRAPH_VAR_NAME, &found_idx));
    TEST_CHECK_U32_EQ(ctx, found_idx, BLUEPRINT_U32_ZERO);

    TEST_CHECK_RESULT(ctx, blueprint_graph_find_variable(&graph, "nonexistent", &found_idx), ENGINE_RESULT_ERR_NOT_FOUND);

    TEST_CHECK_OK(ctx, blueprint_graph_cleanup(&graph));
}

static void test_blueprint_graph_invalid_arguments(TestCaseContext *ctx)
{
    BlueprintGraph graph;
    TEST_CHECK_OK(ctx, blueprint_graph_init(&graph, ctx->allocator));

    TEST_CHECK_RESULT(ctx, blueprint_graph_init(NULL, ctx->allocator), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, blueprint_graph_init(&graph, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, blueprint_graph_cleanup(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, blueprint_graph_add_node(NULL, BLUEPRINT_NODE_KIND_EVENT, BLUEPRINT_U32_ZERO, "Name", BLUEPRINT_F32_ZERO, BLUEPRINT_F32_ZERO, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, blueprint_graph_add_node(&graph, BLUEPRINT_NODE_KIND_EVENT, BLUEPRINT_U32_ZERO, NULL, BLUEPRINT_F32_ZERO, BLUEPRINT_F32_ZERO, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, blueprint_graph_find_node(NULL, BLUEPRINT_U32_ONE, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, blueprint_graph_remove_node(NULL, BLUEPRINT_U32_ONE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, blueprint_graph_connect(NULL, BLUEPRINT_U32_ZERO, BLUEPRINT_U32_ZERO, BLUEPRINT_U32_ONE, BLUEPRINT_U32_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, blueprint_graph_disconnect(NULL, BLUEPRINT_U32_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, blueprint_graph_disconnect(&graph, BLUEPRINT_MAX_CONNECTIONS), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, blueprint_graph_add_variable(NULL, "var", BLUEPRINT_PIN_TYPE_INT, (BlueprintValue){0}, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, blueprint_graph_find_variable(NULL, "var", NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, blueprint_graph_validate(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, blueprint_graph_cleanup(&graph));
}

static const TestCaseDesc k_bp_graph_cases[] = {
    {TEST_CASE_BP_GRAPH_INIT, test_blueprint_graph_init_and_nodes},
    {TEST_CASE_BP_GRAPH_CONN, test_blueprint_graph_connections},
    {TEST_CASE_BP_GRAPH_VARS, test_blueprint_graph_variables},
    {TEST_CASE_BP_GRAPH_INVALID, test_blueprint_graph_invalid_arguments}
};

void test_blueprint_graph_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite;
    memset(&suite, (int)BLUEPRINT_U32_ZERO, sizeof(TestSuiteDesc));
    suite.suite_name = TEST_BP_GRAPH_SUITE_NAME;
    suite.cases = k_bp_graph_cases;
    suite.case_count = sizeof(k_bp_graph_cases) / sizeof(k_bp_graph_cases[BLUEPRINT_U32_ZERO]);
    test_runner_register_suite(runner, &suite);
}
