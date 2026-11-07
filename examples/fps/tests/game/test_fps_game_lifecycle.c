#include "game/test_fps_game_lifecycle.h"
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_game_lifecycle.h"
#include "game/test_fps_game_lifecycle_defs.h"

static void test_lifecycle(TestCaseContext *context)
{
    FpsGame *game = NULL;
    TEST_CHECK_RESULT(context, fps_game_create(context->allocator, NULL, &game), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(context, game == NULL);
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    game->weapons.settings.weapons[FPS_WEAPON_AK47].damage = FPS_KNIFE_SLASH_DAMAGE;
    TEST_CHECK_OK(context, fps_game_restart(game));
    TEST_CHECK_U32_EQ(context, game->weapons.settings.weapons[FPS_WEAPON_AK47].damage, FPS_KNIFE_SLASH_DAMAGE);
    game->has_level_hospital = true;
    game->level_hospital = game->hospital;
    game->level_hospital.rooms[INDEX_FIRST].extents.x = FPS_F32_ZERO;
    TEST_CHECK_RESULT(context, fps_game_restart(game), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}

void test_fps_game_lifecycle_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_FPS_LIFECYCLE_CASE, test_lifecycle}};
    TestSuiteDesc suite = {TEST_FPS_LIFECYCLE_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
