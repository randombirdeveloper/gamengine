#include "game/test_fps_monster_simulation.h"
#include <math.h>
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_monster_simulation.h"
#include "game/test_fps_monster_simulation_defs.h"
static void test_last_death(TestCaseContext *context)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    game->monster_count = U32_ONE;
    FpsMonster *monster = &game->monsters[U32_ZERO];
    uint32_t audio = U32_ZERO;
    TEST_CHECK_OK(context, fps_monster_apply_damage(monster, monster->health, &audio));
    FpsGameInput input = {0};
    input.switch_slot = game->weapons.active_slot;
    TEST_CHECK_OK(context, fps_game_update(game, &input, TEST_MONSTER_SIMULATION_DELTA, NULL));
    TEST_CHECK_TRUE(context, game->is_victory);
    float time = monster->anim_ctrl.anim_time;
    uint32_t score = game->score;
    uint32_t kills = game->kill_count;
    Vec3 position = game->player.position;
    TEST_CHECK_OK(context, fps_game_update(game, &input, TEST_MONSTER_SIMULATION_DELTA, NULL));
    TEST_CHECK_TRUE(context, monster->anim_ctrl.anim_time > time);
    TEST_CHECK_U32_EQ(context, game->score, score);
    TEST_CHECK_U32_EQ(context, game->kill_count, kills);
    TEST_CHECK_FLOAT_NEAR(context, vec3_distance(game->player.position, position), FPS_F32_ZERO, MATH_EPSILON_F32);
    game->is_paused = true;
    time = monster->anim_ctrl.anim_time;
    TEST_CHECK_OK(context, fps_game_update(game, &input, TEST_MONSTER_SIMULATION_DELTA, NULL));
    TEST_CHECK_FLOAT_NEAR(context, monster->anim_ctrl.anim_time, time, MATH_EPSILON_F32);
    game->is_paused = false;
    game->is_game_over = true;
    TEST_CHECK_OK(context, fps_game_update(game, &input, TEST_MONSTER_SIMULATION_DELTA, NULL));
    TEST_CHECK_TRUE(context, monster->anim_ctrl.anim_time > time);
    TEST_CHECK_OK(context, fps_game_update(game, &input, FPS_F32_TWO, NULL));
    TEST_CHECK_FLOAT_NEAR(context, monster->anim_ctrl.anim_time, monster->anim_ctrl.death_duration, MATH_EPSILON_F32);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}
static void test_guards(TestCaseContext *context)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    game->monster_count = U32_ONE;
    FpsMonster *monster = &game->monsters[U32_ZERO];
    monster->is_active = false;
    TEST_CHECK_OK(context, fps_monster_simulation_finish_deaths(game, TEST_MONSTER_SIMULATION_DELTA));
    TEST_CHECK_TRUE(context, monster->anim_ctrl.anim_state != FPS_MONSTER_ANIM_STATE_DEATH);
    TEST_CHECK_RESULT(context, fps_monster_simulation_step(NULL, TEST_MONSTER_SIMULATION_DELTA, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_monster_simulation_finish_deaths(NULL, TEST_MONSTER_SIMULATION_DELTA), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_monster_simulation_finish_deaths(game, NAN), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    game->monster_count = FPS_MONSTER_MAX_COUNT + U32_ONE;
    TEST_CHECK_RESULT(context, fps_monster_simulation_step(game, TEST_MONSTER_SIMULATION_DELTA, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}
void test_fps_monster_simulation_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_MONSTER_SIMULATION_DEATH, test_last_death}, {TEST_MONSTER_SIMULATION_GUARDS, test_guards}};
    TestSuiteDesc suite = {TEST_MONSTER_SIMULATION_SUITE, cases, sizeof(cases) / sizeof(cases[U32_ZERO])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
