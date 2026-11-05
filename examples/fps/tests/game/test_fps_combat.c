#include "game/test_fps_combat.h"
#include "fixtures/fixture_fps_game.h"
#include <math.h>
#include "framework/test_assertions.h"
#include "game/fps_combat.h"
#include "game/test_fps_combat_defs.h"

static void test_aim_occlusion(TestCaseContext *context)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    game->monster_count = FPS_U32_TWO;
    Vec3 target = game->player.position;
    target.z += TEST_COMBAT_TARGET_DISTANCE;
    TEST_CHECK_OK(context, fps_monster_init(&game->monsters[FPS_U32_ZERO], FPS_MONSTER_ZOMBIE, target, FPS_F32_ZERO));
    Vec3 off_axis = game->player.position;
    off_axis.x += TEST_COMBAT_OFF_AXIS;
    TEST_CHECK_OK(context, fps_monster_init(&game->monsters[FPS_U32_ONE], FPS_MONSTER_ZOMBIE, off_axis, FPS_F32_ZERO));
    FpsCombatHit hit = {0};
    TEST_CHECK_OK(context, fps_combat_trace(game, &hit));
    TEST_CHECK_TRUE(context, hit.monster_index == (int32_t)FPS_U32_ZERO);
    TEST_CHECK_TRUE(context, hit.is_backstab);
    TEST_CHECK_FALSE(context, hit.blocked_by_world);
    game->monsters[FPS_U32_ZERO].yaw_degrees = TEST_COMBAT_OPPOSITE_YAW;
    TEST_CHECK_OK(context, fps_combat_trace(game, &hit));
    TEST_CHECK_FALSE(context, hit.is_backstab);
    game->monsters[FPS_U32_ZERO].position.z = game->player.position.z + TEST_COMBAT_BEHIND_WALL_DISTANCE;
    TEST_CHECK_OK(context, fps_combat_trace(game, &hit));
    TEST_CHECK_TRUE(context, hit.monster_index == FPS_TARGET_INDEX_NONE);
    TEST_CHECK_TRUE(context, hit.blocked_by_world);
    game->hospital.doors[FPS_U32_ZERO].is_open = true;
    TEST_CHECK_OK(context, fps_combat_trace(game, &hit));
    TEST_CHECK_TRUE(context, hit.monster_index == (int32_t)FPS_U32_ZERO);
    game->monsters[FPS_U32_ZERO].is_active = false;
    TEST_CHECK_OK(context, fps_combat_trace(game, &hit));
    TEST_CHECK_TRUE(context, hit.monster_index == FPS_TARGET_INDEX_NONE);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}

static void test_invalid_trace(TestCaseContext *context)
{
    FpsCombatHit hit = {0};
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    TEST_CHECK_RESULT(context, fps_combat_trace(NULL, &hit), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_combat_trace(game, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    game->player.pitch_degrees = NAN;
    TEST_CHECK_RESULT(context, fps_combat_trace(game, &hit), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    game->player.pitch_degrees = FPS_F32_ZERO;
    game->monster_count = FPS_MONSTER_MAX_COUNT + FPS_U32_ONE;
    TEST_CHECK_RESULT(context, fps_combat_trace(game, &hit), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}

void test_fps_combat_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_COMBAT_TRACE_CASE, test_aim_occlusion},
        {TEST_COMBAT_INVALID_CASE, test_invalid_trace}
    };
    TestSuiteDesc suite = {TEST_COMBAT_SUITE, cases, sizeof(cases) / sizeof(cases[FPS_U32_ZERO])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
