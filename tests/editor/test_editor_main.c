#include "editor/test_editor_main.h"
#include "core/core_defs.h"
#include "editor/editor_main.h"
#include "editor/test_editor_main_defs.h"
#include "framework/test_assertions.h"

static void test_editor_main_headless_execution(TestCaseContext *ctx)
{
    char *argv[] = {"engine_editor", "--headless"};
    int argc = TEST_EDITOR_MAIN_ARGC_HEADLESS;
    int code = editor_main(argc, argv);
    TEST_CHECK_I64_EQ(ctx, (int64_t)code, (int64_t)EXIT_CODE_SUCCESS);
}

static const TestCaseDesc MAIN_TEST_CASES[] = {
    { TEST_CASE_EDITOR_MAIN_HEADLESS, test_editor_main_headless_execution }
};

void test_editor_main_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_EDITOR_MAIN_SUITE_NAME;
    suite.cases = MAIN_TEST_CASES;
    suite.case_count = sizeof(MAIN_TEST_CASES) / sizeof(MAIN_TEST_CASES[INDEX_FIRST]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
