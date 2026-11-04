#include "game/test_fps_monster_spawn.h"
#include <math.h>
#include <string.h>
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_monster_spawn.h"
#include "game/test_fps_monster_spawn_defs.h"
static void test_spawn(TestCaseContext *context)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    game->has_animation_timing = true;
    game->animation_timing = (FpsMonsterAnimationTiming){FPS_F32_HALF, FPS_F32_ONE, FPS_F32_HALF, FPS_F32_ONE};
    FpsMonsterSpawnRequest request = {FPS_MONSTER_ZOMBIE, vec3_zero(), FPS_F32_ZERO};
    FpsMonster first = {0};
    TEST_CHECK_OK(context, fps_monster_spawn(game, &first, &request));
    uint32_t generation = first.generation;
    TEST_CHECK_FLOAT_NEAR(context, first.anim_ctrl.attack_marker_time, game->animation_timing.attack_marker, MATH_EPSILON_F32);
    first.anim_ctrl.anim_time = FPS_F32_ONE;
    TEST_CHECK_OK(context, fps_monster_spawn(game, &first, &request));
    TEST_CHECK_TRUE(context, first.generation != generation);
    TEST_CHECK_FLOAT_NEAR(context, first.anim_ctrl.anim_time, FPS_F32_ZERO, MATH_EPSILON_F32);
    FpsMonster saved = first;
    generation = game->next_monster_generation;
    game->animation_timing.attack_marker = NAN;
    TEST_CHECK_RESULT(context, fps_monster_spawn(game, &first, &request), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_U32_EQ(context, game->next_monster_generation, generation);
    TEST_CHECK_TRUE(context, memcmp(&first, &saved, sizeof(first)) == I32_ZERO);
    TEST_CHECK_RESULT(context, fps_monster_spawn(NULL, &first, &request), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_monster_spawn(game, NULL, &request), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_monster_spawn(game, &first, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    request.position.x = NAN;
    TEST_CHECK_RESULT(context, fps_monster_spawn(game, &first, &request), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}
void test_fps_monster_spawn_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_MONSTER_SPAWN_CASE, test_spawn}};
    TestSuiteDesc suite = {TEST_MONSTER_SPAWN_SUITE, cases, sizeof(cases) / sizeof(cases[U32_ZERO])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
