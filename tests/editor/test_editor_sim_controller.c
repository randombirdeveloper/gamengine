#include "editor/test_editor_sim_controller.h"
#include <string.h>
#include "core/core_defs.h"
#include "editor/editor_sim_controller.h"
#include "editor/test_editor_sim_controller_defs.h"
#include "framework/test_assertions.h"
#include "math/math_defs.h"

static void test_sim_step(TestCaseContext *ctx)
{
    EditorSimController ctrl;
    EngineResult res = editor_sim_controller_init(&ctrl);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, ctrl.stepped_ticks_count == SIM_ZERO_U32);

    bool should_step = true;
    res = editor_sim_controller_consume_step(&ctrl, &should_step);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FALSE(ctx, should_step);

    res = editor_sim_controller_request_step(&ctrl);
    TEST_CHECK_OK(ctx, res);

    res = editor_sim_controller_consume_step(&ctrl, &should_step);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, should_step);
    TEST_CHECK_TRUE(ctx, ctrl.stepped_ticks_count == SIM_ONE_U32);

    res = editor_sim_controller_consume_step(&ctrl, &should_step);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FALSE(ctx, should_step);
}

static void test_sim_time_scales(TestCaseContext *ctx)
{
    EditorSimController ctrl;
    TEST_CHECK_OK(ctx, editor_sim_controller_init(&ctrl));

    float mult = editor_sim_controller_get_time_scale_multiplier(&ctrl);
    TEST_CHECK_FLOAT_NEAR(ctx, mult, 1.00f, MATH_EPSILON_F32);
    TEST_CHECK_CSTR_EQ(ctx, editor_sim_controller_get_time_scale_label(&ctrl), SIM_LABEL_1_0X);

    TEST_CHECK_OK(ctx, editor_sim_controller_cycle_time_scale(&ctrl));
    mult = editor_sim_controller_get_time_scale_multiplier(&ctrl);
    TEST_CHECK_FLOAT_NEAR(ctx, mult, 2.00f, MATH_EPSILON_F32);

    TEST_CHECK_OK(ctx, editor_sim_controller_set_time_scale_index(&ctrl, 0));
    mult = editor_sim_controller_get_time_scale_multiplier(&ctrl);
    TEST_CHECK_FLOAT_NEAR(ctx, mult, 0.10f, MATH_EPSILON_F32);

    TEST_CHECK_OK(ctx, editor_sim_controller_set_pause_on_collision(&ctrl, true));
    TEST_CHECK_TRUE(ctx, ctrl.pause_on_collision);
}

static void test_sim_invalid_arguments(TestCaseContext *ctx)
{
    EditorSimController ctrl;
    TEST_CHECK_OK(ctx, editor_sim_controller_init(&ctrl));

    bool should_step = false;

    TEST_CHECK_RESULT(ctx, editor_sim_controller_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_sim_controller_request_step(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_sim_controller_consume_step(NULL, &should_step), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_sim_controller_consume_step(&ctrl, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_sim_controller_set_time_scale_index(NULL, 0), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_sim_controller_set_time_scale_index(&ctrl, SIM_TOTAL_TIME_SCALES), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_sim_controller_cycle_time_scale(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_sim_controller_set_pause_on_collision(NULL, true), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_FLOAT_NEAR(ctx, editor_sim_controller_get_time_scale_multiplier(NULL), 1.0f, MATH_EPSILON_F32);
    TEST_CHECK_NOT_NULL(ctx, editor_sim_controller_get_time_scale_label(NULL));
}

static const TestCaseDesc SIM_TEST_CASES[] = {
    { TEST_CASE_SIM_STEP, test_sim_step },
    { TEST_CASE_SIM_TIME_SCALE, test_sim_time_scales },
    { TEST_CASE_SIM_INVALID, test_sim_invalid_arguments }
};

void test_editor_sim_controller_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_SIM_CONTROLLER_SUITE_NAME;
    suite.cases = SIM_TEST_CASES;
    suite.case_count = sizeof(SIM_TEST_CASES) / sizeof(SIM_TEST_CASES[INDEX_FIRST]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
