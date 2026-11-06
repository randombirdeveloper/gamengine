#include "game/test_fps_input_menu.h"
#include "core/core_defs.h"
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_game_module_types.h"
#include "game/fps_input_menu.h"
#include "game/test_fps_input_menu_defs.h"

static void test_guards(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, fps_input_menu_process(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_process(TestCaseContext *ctx)
{
    FpsGameModule *module = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_module_create(ctx->allocator, NULL, NULL, &module));
    TEST_CHECK_OK(ctx, fps_input_menu_process(module));
    TEST_CHECK_OK(ctx, fps_game_module_destroy(module));
}

void test_fps_input_menu_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_FPS_INPUT_MENU_CASE_GUARDS, test_guards},
        {TEST_FPS_INPUT_MENU_CASE_PROCESS, test_process}
    };
    TestSuiteDesc suite = {TEST_FPS_INPUT_MENU_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
