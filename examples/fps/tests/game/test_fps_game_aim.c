#include "game/test_fps_game_aim.h"
#include "core/core_defs.h"
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_game_aim.h"
#include "game/test_fps_game_aim_defs.h"
#include "game/test_fps_tactical_defs.h"

static void test_aim(TestCaseContext *context)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    game->weapons.active_slot = FPS_WEAPON_SNIPER;
    FpsGameInput input = {0};
    input.aim_held = true;
    input.aim_pressed_edge = true;
    TEST_CHECK_OK(context, fps_game_aim_step(game, &input, TEST_TACTICAL_STEP, true, NULL));
    TEST_CHECK_FLOAT_NEAR(context, game->weapons.aim.blend, FPS_F32_ZERO, TEST_TACTICAL_EPSILON);
    TEST_CHECK_OK(context, fps_game_aim_step(game, &input, TEST_TACTICAL_STEP, false, NULL));
    TEST_CHECK_TRUE(context, game->weapons.aim.phase != FPS_AIM_PHASE_IDLE);
    TEST_CHECK_RESULT(context, fps_game_aim_step(NULL, &input, TEST_TACTICAL_STEP, false, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}

void test_fps_game_aim_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_GAME_AIM_CASE, test_aim}};
    const TestSuiteDesc suite = {TEST_GAME_AIM_SUITE, cases, U32_ONE};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
