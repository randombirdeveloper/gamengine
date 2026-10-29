#include "blueprint/test_blueprint_vm.h"
#include <string.h>
#include "blueprint/blueprint_defs.h"
#include "blueprint/blueprint_vm.h"
#include "blueprint/test_blueprint_vm_defs.h"
#include "framework/test_assertions.h"
#include "framework/test_runner.h"

typedef struct TestVmCallbackData
{
    uint32_t called_count;
    uint32_t last_action_id;
} TestVmCallbackData;

static EngineResult test_vm_action_handler(
    void *user_data,
    uint32_t action_id,
    const BlueprintValue *args,
    uint32_t arg_count,
    BlueprintValue *out_res)
{
    (void)args;
    (void)arg_count;
    (void)out_res;
    if (user_data == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    TestVmCallbackData *cb = (TestVmCallbackData *)user_data;
    cb->called_count += BLUEPRINT_U32_ONE;
    cb->last_action_id = action_id;
    return ENGINE_RESULT_OK;
}

static void test_blueprint_vm_init_and_arithmetic(TestCaseContext *ctx)
{
    BlueprintVm vm;
    BlueprintProgram program;
    TEST_CHECK_OK(ctx, blueprint_vm_init(&vm, ctx->allocator));
    TEST_CHECK_OK(ctx, blueprint_program_init(&program, ctx->allocator));

    BlueprintValue imm_a;
    memset(&imm_a, (int)BLUEPRINT_U32_ZERO, sizeof(BlueprintValue));
    imm_a.type = BLUEPRINT_PIN_TYPE_FLOAT;
    imm_a.as.val_f32 = TEST_VM_VAL_A;

    BlueprintValue imm_b;
    memset(&imm_b, (int)BLUEPRINT_U32_ZERO, sizeof(BlueprintValue));
    imm_b.type = BLUEPRINT_PIN_TYPE_FLOAT;
    imm_b.as.val_f32 = TEST_VM_VAL_B;

    BlueprintValue dummy;
    memset(&dummy, (int)BLUEPRINT_U32_ZERO, sizeof(BlueprintValue));

    TEST_CHECK_OK(ctx, blueprint_program_emit(&program, BLUEPRINT_OP_CONST_F32, BLUEPRINT_U32_ZERO, BLUEPRINT_U32_ZERO, BLUEPRINT_U32_ZERO, imm_a));
    TEST_CHECK_OK(ctx, blueprint_program_emit(&program, BLUEPRINT_OP_CONST_F32, BLUEPRINT_U32_ONE, BLUEPRINT_U32_ZERO, BLUEPRINT_U32_ZERO, imm_b));
    TEST_CHECK_OK(ctx, blueprint_program_emit(&program, BLUEPRINT_OP_ADD_F32, BLUEPRINT_U32_ONE + BLUEPRINT_U32_ONE, BLUEPRINT_U32_ZERO, BLUEPRINT_U32_ONE, dummy));
    TEST_CHECK_OK(ctx, blueprint_program_emit(&program, BLUEPRINT_OP_HALT, BLUEPRINT_U32_ZERO, BLUEPRINT_U32_ZERO, BLUEPRINT_U32_ZERO, dummy));

    TEST_CHECK_OK(ctx, blueprint_vm_load_program(&vm, &program));
    TEST_CHECK_OK(ctx, blueprint_vm_run(&vm, TEST_VM_MAX_STEPS));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)vm.state, (uint32_t)BLUEPRINT_VM_STATE_HALTED);

    BlueprintValue res_val;
    TEST_CHECK_OK(ctx, blueprint_vm_get_register(&vm, BLUEPRINT_U32_ONE + BLUEPRINT_U32_ONE, &res_val));
    TEST_CHECK_TRUE(ctx, res_val.as.val_f32 >= TEST_VM_VAL_SUM - BLUEPRINT_F32_EPSILON && res_val.as.val_f32 <= TEST_VM_VAL_SUM + BLUEPRINT_F32_EPSILON);

    TEST_CHECK_OK(ctx, blueprint_vm_cleanup(&vm));
    TEST_CHECK_OK(ctx, blueprint_program_cleanup(&program));
}

static void test_blueprint_vm_action_callback(TestCaseContext *ctx)
{
    BlueprintVm vm;
    BlueprintProgram program;
    TestVmCallbackData cb_data;
    memset(&cb_data, (int)BLUEPRINT_U32_ZERO, sizeof(TestVmCallbackData));

    TEST_CHECK_OK(ctx, blueprint_vm_init(&vm, ctx->allocator));
    TEST_CHECK_OK(ctx, blueprint_program_init(&program, ctx->allocator));
    TEST_CHECK_OK(ctx, blueprint_vm_set_action_handler(&vm, test_vm_action_handler, &cb_data));

    BlueprintValue imm_act;
    memset(&imm_act, (int)BLUEPRINT_U32_ZERO, sizeof(BlueprintValue));
    imm_act.type = BLUEPRINT_PIN_TYPE_INT;
    imm_act.as.val_i32 = (int32_t)TEST_VM_ACTION_PRINT;

    BlueprintValue dummy;
    memset(&dummy, (int)BLUEPRINT_U32_ZERO, sizeof(BlueprintValue));

    TEST_CHECK_OK(ctx, blueprint_program_emit(&program, BLUEPRINT_OP_CALL_ACTION, BLUEPRINT_U32_ZERO, BLUEPRINT_U32_ZERO, BLUEPRINT_U32_ZERO, imm_act));
    TEST_CHECK_OK(ctx, blueprint_program_emit(&program, BLUEPRINT_OP_HALT, BLUEPRINT_U32_ZERO, BLUEPRINT_U32_ZERO, BLUEPRINT_U32_ZERO, dummy));

    TEST_CHECK_OK(ctx, blueprint_vm_load_program(&vm, &program));
    TEST_CHECK_OK(ctx, blueprint_vm_run(&vm, TEST_VM_MAX_STEPS));

    TEST_CHECK_U32_EQ(ctx, cb_data.called_count, BLUEPRINT_U32_ONE);
    TEST_CHECK_U32_EQ(ctx, cb_data.last_action_id, TEST_VM_ACTION_PRINT);

    TEST_CHECK_OK(ctx, blueprint_vm_cleanup(&vm));
    TEST_CHECK_OK(ctx, blueprint_program_cleanup(&program));
}

static void test_blueprint_vm_variables_and_reset(TestCaseContext *ctx)
{
    BlueprintVm vm;
    BlueprintProgram program;
    TEST_CHECK_OK(ctx, blueprint_vm_init(&vm, ctx->allocator));
    TEST_CHECK_OK(ctx, blueprint_program_init(&program, ctx->allocator));

    program.variable_count = BLUEPRINT_U32_ONE;
    program.variables[BLUEPRINT_U32_ZERO].type = BLUEPRINT_PIN_TYPE_FLOAT;
    program.variables[BLUEPRINT_U32_ZERO].initial_value.as.val_f32 = TEST_VM_VAL_A;

    TEST_CHECK_OK(ctx, blueprint_vm_load_program(&vm, &program));

    BlueprintValue read_var;
    TEST_CHECK_OK(ctx, blueprint_vm_get_variable(&vm, BLUEPRINT_U32_ZERO, &read_var));
    TEST_CHECK_TRUE(ctx, read_var.as.val_f32 == TEST_VM_VAL_A);

    BlueprintValue new_var;
    memset(&new_var, (int)BLUEPRINT_U32_ZERO, sizeof(BlueprintValue));
    new_var.type = BLUEPRINT_PIN_TYPE_FLOAT;
    new_var.as.val_f32 = TEST_VM_VAL_B;
    TEST_CHECK_OK(ctx, blueprint_vm_set_variable(&vm, BLUEPRINT_U32_ZERO, new_var));

    TEST_CHECK_OK(ctx, blueprint_vm_get_variable(&vm, BLUEPRINT_U32_ZERO, &read_var));
    TEST_CHECK_TRUE(ctx, read_var.as.val_f32 == TEST_VM_VAL_B);

    TEST_CHECK_OK(ctx, blueprint_vm_reset(&vm));
    TEST_CHECK_OK(ctx, blueprint_vm_get_variable(&vm, BLUEPRINT_U32_ZERO, &read_var));
    TEST_CHECK_TRUE(ctx, read_var.as.val_f32 == TEST_VM_VAL_A);

    TEST_CHECK_OK(ctx, blueprint_vm_cleanup(&vm));
    TEST_CHECK_OK(ctx, blueprint_program_cleanup(&program));
}

static void test_blueprint_vm_invalid_arguments(TestCaseContext *ctx)
{
    BlueprintVm vm;
    BlueprintProgram program;
    TEST_CHECK_OK(ctx, blueprint_vm_init(&vm, ctx->allocator));
    TEST_CHECK_OK(ctx, blueprint_program_init(&program, ctx->allocator));

    TEST_CHECK_RESULT(ctx, blueprint_vm_init(NULL, ctx->allocator), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, blueprint_vm_init(&vm, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, blueprint_vm_cleanup(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, blueprint_vm_load_program(NULL, &program), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, blueprint_vm_load_program(&vm, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, blueprint_vm_set_action_handler(NULL, test_vm_action_handler, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, blueprint_vm_step(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, blueprint_vm_run(NULL, TEST_VM_MAX_STEPS), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, blueprint_vm_reset(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    BlueprintValue dummy;
    memset(&dummy, (int)BLUEPRINT_U32_ZERO, sizeof(BlueprintValue));
    TEST_CHECK_RESULT(ctx, blueprint_vm_set_register(NULL, BLUEPRINT_U32_ZERO, dummy), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, blueprint_vm_get_register(NULL, BLUEPRINT_U32_ZERO, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, blueprint_vm_set_variable(NULL, BLUEPRINT_U32_ZERO, dummy), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, blueprint_vm_get_variable(NULL, BLUEPRINT_U32_ZERO, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, blueprint_vm_cleanup(&vm));
    TEST_CHECK_OK(ctx, blueprint_program_cleanup(&program));
}

static const TestCaseDesc k_bp_vm_cases[] = {
    {TEST_CASE_BP_VM_ARITH, test_blueprint_vm_init_and_arithmetic},
    {TEST_CASE_BP_VM_ACTION, test_blueprint_vm_action_callback},
    {TEST_CASE_BP_VM_VARS, test_blueprint_vm_variables_and_reset},
    {TEST_CASE_BP_VM_INVALID, test_blueprint_vm_invalid_arguments}
};

void test_blueprint_vm_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite;
    memset(&suite, (int)BLUEPRINT_U32_ZERO, sizeof(TestSuiteDesc));
    suite.suite_name = TEST_BP_VM_SUITE_NAME;
    suite.cases = k_bp_vm_cases;
    suite.case_count = sizeof(k_bp_vm_cases) / sizeof(k_bp_vm_cases[BLUEPRINT_U32_ZERO]);
    test_runner_register_suite(runner, &suite);
}
