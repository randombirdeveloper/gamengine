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
    static const uint32_t facts[TEST_FPS_TUT_FACT_COUNT] = {
        FPS_TUTORIAL_FACT_MOVEMENT,
        FPS_TUTORIAL_FACT_INTERACT,
        FPS_TUTORIAL_FACT_PICKUP_WEAPON,
        FPS_TUTORIAL_FACT_RELOAD,
        FPS_TUTORIAL_FACT_FLASH,
        FPS_TUTORIAL_FACT_GRENADE,
        FPS_TUTORIAL_FACT_CUBE_THROW,
        FPS_TUTORIAL_FACT_CHECKPOINT
    };
    static const char *const keys[TEST_FPS_TUT_FACT_COUNT] = {
        FPS_TUTORIAL_FMT_MOVE,
        FPS_TUTORIAL_FMT_INTERACT,
        FPS_TUTORIAL_FMT_PICKUP,
        FPS_TUTORIAL_FMT_RELOAD,
        FPS_TUTORIAL_FMT_FLASH,
        FPS_TUTORIAL_FMT_GRENADE,
        FPS_TUTORIAL_FMT_THROW,
        FPS_TUTORIAL_FMT_CHECKPOINT
    };

    FpsTutorialState tut;
    TEST_CHECK_OK(ctx, fps_tutorial_init(&tut, TEST_FPS_TUT_ZERO));
    char prompt[TEST_FPS_TUT_BUF_SIZE];

    for (uint32_t i = TEST_FPS_TUT_ZERO; i < TEST_FPS_TUT_FACT_COUNT; ++i) {
        TEST_CHECK_OK(ctx, fps_tutorial_trigger_fact(&tut, facts[i]));
        TEST_CHECK_OK(ctx, fps_tutorial_resolve_prompt(&tut, NULL, prompt, TEST_FPS_TUT_BUF_SIZE));
        TEST_CHECK_CSTR_EQ(ctx, prompt, keys[i]);
    }

    TEST_CHECK_OK(ctx, fps_tutorial_trigger_fact(&tut, FPS_TUTORIAL_FACT_CHECKPOINT));
    TEST_CHECK_FALSE(ctx, tut.has_active_prompt);
    TEST_CHECK_OK(ctx, fps_tutorial_resolve_prompt(&tut, NULL, prompt, TEST_FPS_TUT_BUF_SIZE));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)prompt[TEST_FPS_TUT_ZERO], TEST_FPS_TUT_ZERO);
}

static void test_tut_null_guards(TestCaseContext *ctx)
{
    FpsTutorialState tut;
    char buf[TEST_FPS_TUT_SMALL_BUF_SIZE];

    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_tutorial_init(NULL, TEST_FPS_TUT_ZERO)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_tutorial_trigger_fact(NULL, TEST_FPS_TUT_ONE)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_tutorial_dismiss_active(NULL)));
    TEST_CHECK_FALSE(ctx, fps_tutorial_has_seen_fact(NULL, TEST_FPS_TUT_ONE));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_tutorial_resolve_prompt(NULL, NULL, buf, TEST_FPS_TUT_SMALL_BUF_SIZE)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_tutorial_resolve_prompt(&tut, NULL, NULL, TEST_FPS_TUT_SMALL_BUF_SIZE)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_tutorial_resolve_prompt(&tut, NULL, buf, TEST_FPS_TUT_ZERO)));
    TEST_CHECK_OK(ctx, fps_tutorial_init(&tut, TEST_FPS_TUT_ZERO));
    TEST_CHECK_OK(ctx, fps_tutorial_trigger_fact(&tut, FPS_TUTORIAL_FACT_INTERACT));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_tutorial_resolve_prompt(&tut, NULL, buf, TEST_FPS_TUT_TINY_BUF_SIZE)));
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
