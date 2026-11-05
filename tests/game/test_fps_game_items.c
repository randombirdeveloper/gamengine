#include "game/test_fps_game_items.h"
#include "core/core_defs.h"
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_game_items.h"
#include "game/test_fps_game_items_defs.h"

static void test_items(TestCaseContext *context)
{
    FpsGame *game = NULL;
    FpsGameInput input = {0};
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    TEST_CHECK_OK(context, fps_game_items_step_actions(game, &input, TEST_GAME_ITEMS_STEP, NULL));
    TEST_CHECK_OK(context, fps_game_items_step_pickups(game, false, NULL));
    TEST_CHECK_RESULT(context, fps_game_items_step_actions(NULL, &input, TEST_GAME_ITEMS_STEP, NULL),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_game_items_step_pickups(NULL, false, NULL),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}

void test_fps_game_items_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_GAME_ITEMS_CASE, test_items}};
    TestSuiteDesc suite = {TEST_GAME_ITEMS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
