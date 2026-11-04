#include "game/test_fps_gurney_profile.h"
#include "framework/test_assertions.h"
#include "game/fps_gurney_profile.h"
#include "game/test_fps_gurney_profile_defs.h"
#include "math/math_defs.h"

static void test_tuning(TestCaseContext *context)
{
    FpsGurneyTuning tuning = {
        TEST_FPS_GURNEY_PROFILE_APPROACH,
        TEST_FPS_GURNEY_PROFILE_LOWER,
        TEST_FPS_GURNEY_PROFILE_RISE
    };
    FpsGurneyInteraction state = {0};
    TEST_CHECK_OK(context, fps_gurney_interaction_init_with_tuning(
        &state, &tuning));
    TEST_CHECK_FLOAT_NEAR(context, state.profile.approach_duration,
        TEST_FPS_GURNEY_PROFILE_APPROACH, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(context, state.profile.lowering_duration,
        TEST_FPS_GURNEY_PROFILE_LOWER, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(context, state.profile.rising_duration,
        TEST_FPS_GURNEY_PROFILE_RISE, MATH_EPSILON_F32);
    TEST_CHECK_RESULT(context, fps_gurney_interaction_init_with_tuning(
        NULL, &tuning), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc CASES[] = {
    {TEST_FPS_GURNEY_PROFILE_CASE_TUNING, test_tuning}
};

void test_fps_gurney_profile_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_FPS_GURNEY_PROFILE_SUITE,
        .cases = CASES,
        .case_count = sizeof(CASES) / sizeof(CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
