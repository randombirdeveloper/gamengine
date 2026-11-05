#include "game/test_fps_render_snapshot.h"
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_game_interpolation.h"
#include "game/test_fps_render_snapshot_defs.h"
#include "math/math_defs.h"
static void test_capture(TestCaseContext *context)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    FpsRenderSnapshot before = {0};
    FpsRenderSnapshot after = {0};
    FpsRenderSnapshot rendered = {0};
    TEST_CHECK_OK(context, fps_render_snapshot_capture(game, &before));
    uint32_t generation = game->monsters[INDEX_FIRST].generation;
    TEST_CHECK_OK(context, fps_game_spawn_monsters(game));
    TEST_CHECK_TRUE(context, generation != game->monsters[INDEX_FIRST].generation);
    game->monsters[INDEX_FIRST].position.x += FPS_F32_TWO;
    TEST_CHECK_OK(context, fps_render_snapshot_capture(game, &after));
    TEST_CHECK_OK(context, fps_game_interpolate_state(&before, &after, FPS_F32_HALF, &rendered));
    TEST_CHECK_FLOAT_NEAR(context, rendered.monsters[INDEX_FIRST].position.x,
        after.monsters[INDEX_FIRST].position.x, MATH_EPSILON_F32);
    after.session_generation += FPS_U32_ONE;
    after.player.position.x += FPS_F32_TWO;
    TEST_CHECK_OK(context, fps_game_interpolate_state(&before, &after, FPS_F32_ZERO, &rendered));
    TEST_CHECK_FLOAT_NEAR(context, rendered.player.position.x, after.player.position.x, MATH_EPSILON_F32);
    TEST_CHECK_RESULT(context, fps_render_snapshot_capture(NULL, &before), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_render_snapshot_capture(game, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    game->monster_count = FPS_MONSTER_MAX_COUNT + FPS_U32_ONE;
    TEST_CHECK_RESULT(context, fps_render_snapshot_capture(game, &before), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_game_destroy(game));
    TEST_CHECK_TRUE(context, before.monster_count > FPS_U32_ZERO);
    TEST_CHECK_TRUE(context, before.weapons.active_slot < FPS_WEAPON_COUNT);
}
void test_fps_render_snapshot_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_FPS_RENDER_SNAPSHOT_CASE, test_capture}};
    TestSuiteDesc suite = {TEST_FPS_RENDER_SNAPSHOT_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
