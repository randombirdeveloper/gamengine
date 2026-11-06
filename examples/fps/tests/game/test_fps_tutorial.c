#include "game/test_fps_tutorial.h"
#include <string.h>
#include "game/fps_tutorial.h"
#include "game/test_fps_tutorial_defs.h"
#include "framework/test_assertions.h"

static void test_init_and_facts(TestCaseContext *ctx)
{
    FpsTutorialState tut;
    TEST_CHECK_OK(ctx, fps_tutorial_init(&tut, FPS_TUTORIAL_FACT_MOVEMENT));
    TEST_CHECK_TRUE(ctx, fps_tutorial_has_seen_fact(&tut, FPS_TUTORIAL_FACT_MOVEMENT));
    TEST_CHECK_FALSE(ctx, fps_tutorial_has_seen_fact(&tut, FPS_TUTORIAL_FACT_INTERACT));
    TEST_CHECK_FALSE(ctx, tut.has_active_prompt);

    TEST_CHECK_OK(ctx, fps_tutorial_trigger_fact(&tut, FPS_TUTORIAL_FACT_INTERACT));
    TEST_CHECK_TRUE(ctx, tut.has_active_prompt);
    TEST_CHECK_U32_EQ(ctx, tut.active_fact, FPS_TUTORIAL_FACT_INTERACT);
    TEST_CHECK_TRUE(ctx, fps_tutorial_has_seen_fact(&tut, FPS_TUTORIAL_FACT_INTERACT));

    TEST_CHECK_OK(ctx, fps_tutorial_dismiss_active(&tut));
    TEST_CHECK_FALSE(ctx, tut.has_active_prompt);

    TEST_CHECK_OK(ctx, fps_tutorial_trigger_fact(&tut, FPS_TUTORIAL_FACT_INTERACT));
    TEST_CHECK_FALSE(ctx, tut.has_active_prompt);
}

static void test_dismiss_and_resolve(TestCaseContext *ctx)
{
    FpsTutorialState tut;
    TEST_CHECK_OK(ctx, fps_tutorial_init(&tut, 0u));
    TEST_CHECK_OK(ctx, fps_tutorial_trigger_fact(&tut, FPS_TUTORIAL_FACT_RELOAD));

    char prompt[TEST_FPS_TUT_BUF_SIZE];
    TEST_CHECK_OK(ctx, fps_tutorial_resolve_prompt(&tut, NULL, prompt, TEST_FPS_TUT_BUF_SIZE));
    TEST_CHECK_CSTR_EQ(ctx, prompt, FPS_TUTORIAL_FMT_RELOAD);

    TEST_CHECK_OK(ctx, fps_tutorial_dismiss_active(&tut));
    TEST_CHECK_OK(ctx, fps_tutorial_resolve_prompt(&tut, NULL, prompt, TEST_FPS_TUT_BUF_SIZE));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)prompt[0], 0u);
}

static void test_tut_null_guards(TestCaseContext *ctx)
{
    FpsTutorialState tut;
    char buf[16];

    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_tutorial_init(NULL, 0u)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_tutorial_trigger_fact(NULL, 1u)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_tutorial_dismiss_active(NULL)));
    TEST_CHECK_FALSE(ctx, fps_tutorial_has_seen_fact(NULL, 1u));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_tutorial_resolve_prompt(NULL, NULL, buf, 16u)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_tutorial_resolve_prompt(&tut, NULL, NULL, 16u)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_tutorial_resolve_prompt(&tut, NULL, buf, 0u)));
}

static const TestCaseDesc k_cases[] = {
    {TEST_FPS_TUT_INIT_AND_FACTS, test_init_and_facts},
    {TEST_FPS_TUT_DISMISS_AND_RESOLVE, test_dismiss_and_resolve},
    {TEST_FPS_TUT_NULL_GUARDS, test_tut_null_guards}
};

void test_fps_tutorial_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_FPS_TUTORIAL_SUITE;
    suite.cases = k_cases;
    suite.case_count = sizeof(k_cases) / sizeof(k_cases[TEST_FPS_TUT_FIRST_INDEX]);
    test_runner_register_suite(runner, &suite);
}
