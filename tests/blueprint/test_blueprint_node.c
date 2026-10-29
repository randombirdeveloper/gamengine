#include "blueprint/test_blueprint_node.h"
#include <string.h>
#include "blueprint/blueprint_defs.h"
#include "blueprint/blueprint_node.h"
#include "blueprint/test_blueprint_node_defs.h"
#include "framework/test_assertions.h"
#include "framework/test_runner.h"

static void test_blueprint_node_init_and_pins(TestCaseContext *ctx)
{
    BlueprintNode node;
    TEST_CHECK_OK(ctx, blueprint_node_init(&node, TEST_BP_NODE_ID_ONE, BLUEPRINT_NODE_KIND_MATH, TEST_BP_NODE_SUBTYPE, "AddNode", TEST_BP_POS_X, TEST_BP_POS_Y));
    TEST_CHECK_U32_EQ(ctx, node.id, TEST_BP_NODE_ID_ONE);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)node.kind, (uint32_t)BLUEPRINT_NODE_KIND_MATH);
    TEST_CHECK_U32_EQ(ctx, node.pin_count, BLUEPRINT_U32_ZERO);

    BlueprintValue def_val;
    memset(&def_val, (int)BLUEPRINT_U32_ZERO, sizeof(BlueprintValue));
    def_val.type = BLUEPRINT_PIN_TYPE_FLOAT;
    def_val.as.val_f32 = TEST_BP_DEFAULT_F32;

    uint32_t pin_idx = BLUEPRINT_U32_ZERO;
    TEST_CHECK_OK(ctx, blueprint_node_add_pin(&node, TEST_BP_PIN_NAME, BLUEPRINT_PIN_TYPE_FLOAT, BLUEPRINT_PIN_DIR_INPUT, def_val, &pin_idx));
    TEST_CHECK_U32_EQ(ctx, pin_idx, BLUEPRINT_U32_ZERO);
    TEST_CHECK_U32_EQ(ctx, node.pin_count, BLUEPRINT_U32_ONE);

    uint32_t found_idx = BLUEPRINT_U32_ZERO;
    TEST_CHECK_OK(ctx, blueprint_node_find_pin(&node, TEST_BP_PIN_NAME, BLUEPRINT_PIN_DIR_INPUT, &found_idx));
    TEST_CHECK_U32_EQ(ctx, found_idx, BLUEPRINT_U32_ZERO);

    const BlueprintPin *pin = NULL;
    TEST_CHECK_OK(ctx, blueprint_node_get_pin(&node, BLUEPRINT_U32_ZERO, &pin));
    TEST_CHECK_TRUE(ctx, pin != NULL);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)pin->type, (uint32_t)BLUEPRINT_PIN_TYPE_FLOAT);
}

static void test_blueprint_node_pin_default_value(TestCaseContext *ctx)
{
    BlueprintNode node;
    TEST_CHECK_OK(ctx, blueprint_node_init(&node, TEST_BP_NODE_ID_ONE, BLUEPRINT_NODE_KIND_ACTION, BLUEPRINT_U32_ZERO, "ActionNode", TEST_BP_POS_X, TEST_BP_POS_Y));

    BlueprintValue initial_val;
    memset(&initial_val, (int)BLUEPRINT_U32_ZERO, sizeof(BlueprintValue));
    initial_val.type = BLUEPRINT_PIN_TYPE_INT;
    initial_val.as.val_i32 = BLUEPRINT_I32_ZERO;

    uint32_t pin_idx = BLUEPRINT_U32_ZERO;
    TEST_CHECK_OK(ctx, blueprint_node_add_pin(&node, TEST_BP_PIN_NAME, BLUEPRINT_PIN_TYPE_INT, BLUEPRINT_PIN_DIR_INPUT, initial_val, &pin_idx));

    BlueprintValue new_val;
    memset(&new_val, (int)BLUEPRINT_U32_ZERO, sizeof(BlueprintValue));
    new_val.type = BLUEPRINT_PIN_TYPE_INT;
    new_val.as.val_i32 = (int32_t)TEST_BP_NODE_SUBTYPE;
    TEST_CHECK_OK(ctx, blueprint_node_set_pin_default(&node, pin_idx, new_val));

    const BlueprintPin *pin = NULL;
    TEST_CHECK_OK(ctx, blueprint_node_get_pin(&node, pin_idx, &pin));
    TEST_CHECK_TRUE(ctx, pin != NULL);
    TEST_CHECK_TRUE(ctx, pin->default_value.as.val_i32 == (int32_t)TEST_BP_NODE_SUBTYPE);
}

static void test_blueprint_node_pin_capacity(TestCaseContext *ctx)
{
    BlueprintNode node;
    TEST_CHECK_OK(ctx, blueprint_node_init(&node, TEST_BP_NODE_ID_ONE, BLUEPRINT_NODE_KIND_MATH, BLUEPRINT_U32_ZERO, "MathNode", TEST_BP_POS_X, TEST_BP_POS_Y));

    BlueprintValue dummy;
    memset(&dummy, (int)BLUEPRINT_U32_ZERO, sizeof(BlueprintValue));

    for (uint32_t i = BLUEPRINT_U32_ZERO; i < BLUEPRINT_MAX_PINS_PER_NODE; ++i) {
        TEST_CHECK_OK(ctx, blueprint_node_add_pin(&node, "p", BLUEPRINT_PIN_TYPE_EXEC, BLUEPRINT_PIN_DIR_OUTPUT, dummy, NULL));
    }
    TEST_CHECK_RESULT(ctx, blueprint_node_add_pin(&node, "p_overflow", BLUEPRINT_PIN_TYPE_EXEC, BLUEPRINT_PIN_DIR_OUTPUT, dummy, NULL), ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);
}

static void test_blueprint_node_invalid_arguments(TestCaseContext *ctx)
{
    BlueprintNode node;
    memset(&node, (int)BLUEPRINT_U32_ZERO, sizeof(BlueprintNode));
    BlueprintValue dummy;
    memset(&dummy, (int)BLUEPRINT_U32_ZERO, sizeof(BlueprintValue));

    TEST_CHECK_RESULT(ctx, blueprint_node_init(NULL, BLUEPRINT_U32_ONE, BLUEPRINT_NODE_KIND_MATH, BLUEPRINT_U32_ZERO, "Name", TEST_BP_POS_X, TEST_BP_POS_Y), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, blueprint_node_init(&node, BLUEPRINT_U32_ONE, BLUEPRINT_NODE_KIND_MATH, BLUEPRINT_U32_ZERO, NULL, TEST_BP_POS_X, TEST_BP_POS_Y), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, blueprint_node_add_pin(NULL, "pin", BLUEPRINT_PIN_TYPE_FLOAT, BLUEPRINT_PIN_DIR_INPUT, dummy, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, blueprint_node_add_pin(&node, NULL, BLUEPRINT_PIN_TYPE_FLOAT, BLUEPRINT_PIN_DIR_INPUT, dummy, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, blueprint_node_find_pin(NULL, "pin", BLUEPRINT_PIN_DIR_INPUT, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, blueprint_node_find_pin(&node, NULL, BLUEPRINT_PIN_DIR_INPUT, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, blueprint_node_set_pin_default(NULL, BLUEPRINT_U32_ZERO, dummy), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, blueprint_node_set_pin_default(&node, BLUEPRINT_MAX_PINS_PER_NODE, dummy), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, blueprint_node_get_pin(NULL, BLUEPRINT_U32_ZERO, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_bp_node_cases[] = {
    {TEST_CASE_BP_NODE_INIT, test_blueprint_node_init_and_pins},
    {TEST_CASE_BP_NODE_DEFAULT, test_blueprint_node_pin_default_value},
    {TEST_CASE_BP_NODE_CAPACITY, test_blueprint_node_pin_capacity},
    {TEST_CASE_BP_NODE_INVALID, test_blueprint_node_invalid_arguments}
};

void test_blueprint_node_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite;
    memset(&suite, (int)BLUEPRINT_U32_ZERO, sizeof(TestSuiteDesc));
    suite.suite_name = TEST_BP_NODE_SUITE_NAME;
    suite.cases = k_bp_node_cases;
    suite.case_count = sizeof(k_bp_node_cases) / sizeof(k_bp_node_cases[BLUEPRINT_U32_ZERO]);
    test_runner_register_suite(runner, &suite);
}
