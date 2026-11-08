#include "game/test_fps_game_player.h"
#include "core/core_defs.h"
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_game_player.h"
#include "game/test_fps_game_player_defs.h"
static void test_guards(TestCaseContext *context)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    FpsGameInput input = {0};
    TEST_CHECK_OK(context, fps_game_player_step_energy_actions(game, &input, TEST_FPS_GAME_PLAYER_DT));
    TEST_CHECK_OK(context, fps_game_player_step(game, &input, TEST_FPS_GAME_PLAYER_DT, NULL));
    TEST_CHECK_RESULT(context, fps_game_player_step(NULL, &input, TEST_FPS_GAME_PLAYER_DT, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_game_player_step_energy_actions(game, NULL, TEST_FPS_GAME_PLAYER_DT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}
void test_fps_game_player_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_FPS_GAME_PLAYER_CASE, test_guards}};
    const TestSuiteDesc suite = {TEST_FPS_GAME_PLAYER_SUITE, cases, U32_ONE};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
