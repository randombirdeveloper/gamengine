#include "game/test_fps_monster_hearing.h"
#include <math.h>
#include "game/fps_monster_world.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "fixtures/fixture_fps_game.h"
#include "game/fps_monster_hearing.h"
#include "game/test_fps_tactical_defs.h"
#include "game/test_fps_monster_hearing_defs.h"

static void test_behavior(TestCaseContext *context)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    game->has_interaction_tuning = true;
    game->interaction_tuning.tactical.hearing_radius = TEST_TACTICAL_HEARING;
    game->interaction_tuning.tactical.clear_sound_ratio = TEST_TACTICAL_CLEAR_RATIO;
    game->interaction_tuning.tactical.uncertainty_radius = TEST_TACTICAL_UNCERTAINTY;
    game->interaction_tuning.tactical.search_seconds = TEST_TACTICAL_SEARCH;
    Vec3 center = game->hospital.rooms[U32_ZERO].center;
    center.y = FPS_F32_ZERO;
    FpsMonster monster = {0};
    TEST_CHECK_OK(context, fps_monster_init(&monster, FPS_MONSTER_ZOMBIE, center, FPS_F32_ZERO));
    Vec3 source = vec3_add(center, vec3_create(TEST_TACTICAL_DISTANCE, FPS_F32_ZERO, FPS_F32_ZERO));
    TEST_CHECK_OK(context, fps_noise_field_add_shot(&game->noise_field, FPS_WEAPON_SNIPER, source, NULL));
    TEST_CHECK_OK(context, fps_monster_hearing_listen(game, &monster, TEST_TACTICAL_STEP));
    TEST_CHECK_FLOAT_NEAR(context, monster.perception.memory_timer, FPS_F32_ZERO, TEST_TACTICAL_EPSILON);
    for (uint32_t index = U32_ONE; index < FPS_NOISE_REQUIRED_SHOTS; index += U32_ONE) {
        TEST_CHECK_OK(context, fps_noise_field_add_shot(&game->noise_field, FPS_WEAPON_GLOCK, source, NULL));
    }
    TEST_CHECK_OK(context, fps_monster_hearing_listen(game, &monster, TEST_TACTICAL_STEP));
    TEST_CHECK_U32_EQ(context, monster.perception.state, FPS_AI_STATE_INVESTIGATE);
    TEST_CHECK_TRUE(context, monster.perception.memory_timer > FPS_F32_ZERO);
    Vec3 remembered = monster.perception.investigate_pos;
    game->player.position.x += TEST_TACTICAL_DISTANCE;
    TEST_CHECK_OK(context, fps_noise_field_update(&game->noise_field, TEST_TACTICAL_LIFETIME));
    TEST_CHECK_OK(context, fps_monster_hearing_listen(game, &monster, TEST_TACTICAL_STEP));
    TEST_CHECK_FLOAT_NEAR(context, vec3_distance(remembered, monster.perception.investigate_pos), FPS_F32_ZERO, TEST_TACTICAL_EPSILON);
    monster.perception.memory_timer = FPS_F32_ZERO;
    TEST_CHECK_OK(context, fps_monster_hearing_move(&monster, &game->hospital, TEST_TACTICAL_STEP));
    TEST_CHECK_U32_EQ(context, monster.ai_state, FPS_AI_STATE_IDLE);
    TEST_CHECK_RESULT(context, fps_monster_hearing_move(NULL, &game->hospital, TEST_TACTICAL_STEP), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_monster_hearing_listen(NULL, &monster, TEST_TACTICAL_STEP), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}

static void test_darkness(TestCaseContext *context)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    Vec3 center = game->hospital.rooms[U32_ZERO].center;
    center.y = FPS_F32_ZERO;
    FpsMonster monster = {0};
    TEST_CHECK_OK(context, fps_monster_init(&monster, FPS_MONSTER_ZOMBIE, center, FPS_F32_ZERO));
    game->player.position = vec3_add(center, vec3_create(TEST_TACTICAL_DISTANCE, FPS_F32_ZERO, FPS_F32_ZERO));
    monster.ai_state = FPS_AI_STATE_CHASE;
    monster.perception.memory_timer = TEST_TACTICAL_SEARCH;
    TEST_CHECK_OK(context, fps_ai_perception_set_darkness(&monster.perception, true));
    uint32_t audio = U32_ZERO;
    uint32_t damage = U32_ZERO;
    TEST_CHECK_OK(context, fps_monster_step_world(&monster, &game->hospital, &game->player,
        TEST_TACTICAL_STEP, &audio, &damage));
    TEST_CHECK_FLOAT_NEAR(context, vec3_distance(center, monster.position), FPS_F32_ZERO, TEST_TACTICAL_EPSILON);
    TEST_CHECK_U32_EQ(context, damage, U32_ZERO);
    monster.perception.memory_timer = TEST_TACTICAL_SEARCH;
    monster.perception.investigate_pos = vec3_add(center, vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_TACTICAL_DISTANCE));
    TEST_CHECK_OK(context, fps_monster_step_world(&monster, &game->hospital, &game->player,
        TEST_TACTICAL_STEP, &audio, &damage));
    TEST_CHECK_TRUE(context, monster.position.z > center.z);
    TEST_CHECK_FLOAT_NEAR(context, monster.position.x, center.x, TEST_TACTICAL_EPSILON);
    TEST_CHECK_U32_EQ(context, damage, U32_ZERO);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}

void test_fps_monster_hearing_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_TACTICAL_BURST_CASE, test_behavior}, {TEST_TACTICAL_DARK_CASE, test_darkness}};
    const TestSuiteDesc suite = {TEST_FPS_MONSTER_HEARING_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
