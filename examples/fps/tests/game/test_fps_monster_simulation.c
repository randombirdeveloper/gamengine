#include "game/test_fps_monster_simulation.h"
#include <math.h>
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_monster_simulation.h"
#include "game/test_fps_monster_simulation_defs.h"
#include "game/fps_level_settings.h"
#include "game/test_fps_gpu_fixture.h"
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
static void test_budget(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    TEST_CHECK_OK(context, fps_level_settings_load(context->allocator, &fixture.vfs, &game->hospital));
    game->hospital.has_props = false;
    game->hospital.navigation.path_queries_per_tick = U32_ONE;
    game->monster_count = TEST_MONSTER_SIMULATION_ACTORS;
    game->player.position = game->hospital.rooms[TEST_MONSTER_SIMULATION_TO_ROOM].center;
    for (uint32_t index = U32_ZERO; index < game->monster_count; index += U32_ONE) {
        TEST_CHECK_OK(context, fps_monster_init(&game->monsters[index], FPS_MONSTER_ZOMBIE,
            game->hospital.rooms[TEST_MONSTER_SIMULATION_FROM_ROOM].center, FPS_F32_ZERO));
        game->monsters[index].ai_state = FPS_AI_STATE_CHASE;
    }
    for (uint32_t tick = U32_ZERO; tick < TEST_MONSTER_SIMULATION_ACTORS; tick += U32_ONE) {
        TEST_CHECK_OK(context, fps_monster_simulation_step(game, TEST_MONSTER_SIMULATION_DELTA, NULL));
        uint32_t queries = U32_ZERO;
        uint32_t resolved = U32_ZERO;
        for (uint32_t index = U32_ZERO; index < game->monster_count; index += U32_ONE) {
            if (game->monsters[index].nav_path.query_used) { queries += U32_ONE; }
            if (game->monsters[index].nav_path.has_query) { resolved += U32_ONE; }
        }
        TEST_CHECK_U32_EQ(context, queries, U32_ONE);
        TEST_CHECK_U32_EQ(context, resolved, tick + U32_ONE);
    }
    for (uint32_t index = U32_ZERO; index < game->monster_count; index += U32_ONE) {
        TEST_CHECK_TRUE(context, game->monsters[index].nav_path.has_query);
        TEST_CHECK_FALSE(context, game->monsters[index].nav_path.has_path);
    }
    TEST_CHECK_OK(context, fps_game_destroy(game));
    test_fps_gpu_fixture_cleanup(&fixture);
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
    game->hospital.navigation.path_queries_per_tick = U32_ZERO;
    TEST_CHECK_RESULT(context, fps_monster_simulation_step(game, TEST_MONSTER_SIMULATION_DELTA, NULL), ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
    game->monster_count = FPS_MONSTER_MAX_COUNT + U32_ONE;
    TEST_CHECK_RESULT(context, fps_monster_simulation_step(game, TEST_MONSTER_SIMULATION_DELTA, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}
static void test_reinforcement_wave(TestCaseContext *context)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    game->waves_enabled = true;
    game->monster_count = U32_ONE;
    game->player.position = game->hospital.rooms[TEST_MONSTER_SIMULATION_TO_ROOM].center;
    FpsMonster *monster = &game->monsters[U32_ZERO];
    TEST_CHECK_OK(context, fps_monster_init(monster, FPS_MONSTER_ZOMBIE, game->player.position, FPS_F32_ZERO));
    uint32_t audio = U32_ZERO;
    TEST_CHECK_OK(context, fps_monster_apply_damage(monster, monster->health, &audio));
    TEST_CHECK_OK(context, fps_monster_simulation_step(game, TEST_MONSTER_SIMULATION_DELTA, NULL));
    TEST_CHECK_U32_EQ(context, game->monster_count, U32_TWO);
    TEST_CHECK_FALSE(context, game->is_victory);
    TEST_CHECK_TRUE(context, game->monsters[U32_ONE].is_active);
    TEST_CHECK_U32_EQ(context, game->monsters[U32_ONE].monster_kind, FPS_MONSTER_GOLEM);
    TEST_CHECK_U32_EQ(context, game->monsters[U32_ONE].ai_state, FPS_AI_STATE_CHASE);
    TEST_CHECK_OK(context, fps_monster_apply_damage(&game->monsters[U32_ONE], game->monsters[U32_ONE].health, &audio));
    TEST_CHECK_OK(context, fps_monster_simulation_step(game, TEST_MONSTER_SIMULATION_DELTA, NULL));
    TEST_CHECK_TRUE(context, game->is_victory);

    game->is_victory = false;
    game->current_wave = U32_TWO;
    game->monster_count = FPS_MONSTER_MAX_COUNT;
    for (uint32_t i = U32_ZERO; i < FPS_MONSTER_MAX_COUNT; i += U32_ONE) {
        game->monsters[i].is_active = false;
        game->monsters[i].ai_state = FPS_AI_STATE_DEAD;
        game->monsters[i].anim_ctrl.anim_state = FPS_MONSTER_ANIM_STATE_DEATH;
        game->monsters[i].anim_ctrl.death_duration = FPS_F32_ONE;
        game->monsters[i].anim_ctrl.anim_time = FPS_F32_ONE;
    }
    game->player.position = game->hospital.rooms[TEST_MONSTER_SIMULATION_FROM_ROOM].center;
    TEST_CHECK_OK(context, fps_monster_simulation_step(game, TEST_MONSTER_SIMULATION_DELTA, NULL));
    TEST_CHECK_U32_EQ(context, game->monster_count, FPS_MONSTER_MAX_COUNT);
    TEST_CHECK_TRUE(context, game->monsters[U32_ZERO].is_active);
    TEST_CHECK_TRUE(context, game->monsters[U32_ONE].is_active);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}
static void test_build_wall_breach(TestCaseContext *context)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    game->monster_count = U32_ONE;
    FpsMonster *monster = &game->monsters[U32_ZERO];
    Vec3 pos = game->hospital.rooms[U32_ZERO].center;
    Vec3 off_center = vec3_create(pos.x + FPS_F32_ONE, pos.y, pos.z);
    TEST_CHECK_OK(context, fps_monster_init(monster, FPS_MONSTER_ZOMBIE, off_center, FPS_F32_ZERO));
    monster->ai_state = FPS_AI_STATE_CHASE;
    uint32_t wall_idx = U32_ZERO;
    TEST_CHECK_OK(context, fps_build_wall_spawn(&game->build_walls, pos, FPS_F32_ZERO, &wall_idx));
    uint32_t initial_hp = game->build_walls.walls[wall_idx].health;
    TEST_CHECK_OK(context, fps_monster_simulation_step(game, TEST_MONSTER_SIMULATION_DELTA, NULL));
    TEST_CHECK_TRUE(context, game->build_walls.walls[wall_idx].health + U32_ONE < initial_hp);
    TEST_CHECK_FLOAT_NEAR(context, monster->attack_timer, monster->attack_cooldown, MATH_EPSILON_F32);
    uint32_t hp_after_first = game->build_walls.walls[wall_idx].health;
    TEST_CHECK_OK(context, fps_monster_simulation_step(game, TEST_MONSTER_SIMULATION_DELTA, NULL));
    TEST_CHECK_U32_EQ(context, game->build_walls.walls[wall_idx].health, hp_after_first);
    game->build_walls.walls[wall_idx].health = U32_ONE;
    monster->attack_timer = FPS_F32_ZERO;
    monster->position = off_center;
    uint32_t rev_before = game->hospital.nav_revision;
    TEST_CHECK_OK(context, fps_monster_simulation_step(game, TEST_MONSTER_SIMULATION_DELTA, NULL));
    TEST_CHECK_FALSE(context, game->build_walls.walls[wall_idx].is_active);
    TEST_CHECK_U32_EQ(context, game->hospital.nav_revision, rev_before + U32_ONE);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}
void test_fps_monster_simulation_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_MONSTER_SIMULATION_DEATH, test_last_death}, {TEST_MONSTER_SIMULATION_GUARDS, test_guards},
        {TEST_MONSTER_SIMULATION_BUDGET, test_budget}, {TEST_MONSTER_SIMULATION_WAVE, test_reinforcement_wave},
        {TEST_MONSTER_SIMULATION_WALL_BREACH, test_build_wall_breach}};
    TestSuiteDesc suite = {TEST_MONSTER_SIMULATION_SUITE, cases, sizeof(cases) / sizeof(cases[U32_ZERO])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
