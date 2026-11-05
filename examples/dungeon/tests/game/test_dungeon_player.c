#include "game/test_dungeon_player.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/dungeon_defs.h"
#include "game/dungeon_player.h"
#include "game/test_dungeon_player_defs.h"

static void test_dungeon_player_movement_and_collision(TestCaseContext *ctx)
{
    DungeonPlayer player = {0};
    DungeonMatrix matrix = {0};
    TEST_CHECK_OK(ctx, dungeon_matrix_init(&matrix, DUNGEON_TILE_FLOOR));

    Vec3 spawn_pos = vec3_create(TEST_PLAYER_SPAWN_X, TEST_PLAYER_SPAWN_Y, DUNGEON_F32_ZERO);
    TEST_CHECK_OK(ctx, dungeon_player_init(&player, spawn_pos));
    TEST_CHECK_TRUE(ctx, player.position.x == TEST_PLAYER_SPAWN_X);
    TEST_CHECK_TRUE(ctx, player.position.y == TEST_PLAYER_SPAWN_Y);
    TEST_CHECK_U32_EQ(ctx, player.facing_direction, DUNGEON_DIR_SOUTH);

    TEST_CHECK_OK(ctx, dungeon_player_move(&player, &matrix, TEST_PLAYER_MOVE_AXIS_POS, DUNGEON_F32_ZERO, TEST_PLAYER_DELTA_TIME));
    TEST_CHECK_TRUE(ctx, player.position.x > TEST_PLAYER_SPAWN_X);
    TEST_CHECK_U32_EQ(ctx, player.facing_direction, DUNGEON_DIR_EAST);

    TEST_CHECK_OK(ctx, dungeon_player_move(&player, &matrix, DUNGEON_F32_ZERO, TEST_PLAYER_MOVE_AXIS_NEG, TEST_PLAYER_DELTA_TIME));
    TEST_CHECK_U32_EQ(ctx, player.facing_direction, DUNGEON_DIR_NORTH);

    TEST_CHECK_OK(ctx, dungeon_matrix_clear(&matrix, DUNGEON_TILE_WALL));
    float x_before = player.position.x;
    float y_before = player.position.y;
    TEST_CHECK_OK(ctx, dungeon_player_move(&player, &matrix, TEST_PLAYER_MOVE_AXIS_POS, DUNGEON_F32_ZERO, TEST_PLAYER_DELTA_TIME));
    TEST_CHECK_TRUE(ctx, player.position.x == x_before);
    TEST_CHECK_TRUE(ctx, player.position.y == y_before);
}

static void test_dungeon_player_combat_and_health(TestCaseContext *ctx)
{
    DungeonPlayer player = {0};
    Vec3 spawn_pos = vec3_create(TEST_PLAYER_SPAWN_X, TEST_PLAYER_SPAWN_Y, DUNGEON_F32_ZERO);
    TEST_CHECK_OK(ctx, dungeon_player_init(&player, spawn_pos));
    TEST_CHECK_TRUE(ctx, player.health == DUNGEON_PLAYER_MAX_HP);
    TEST_CHECK_U32_EQ(ctx, dungeon_player_get_combo(&player), DUNGEON_COMBO_STEP_FIRST);
    TEST_CHECK_U32_EQ(ctx, dungeon_player_get_combo(NULL), DUNGEON_U32_ZERO);

    TEST_CHECK_OK(ctx, dungeon_player_take_damage(&player, TEST_PLAYER_SAMPLE_DAMAGE));
    TEST_CHECK_TRUE(ctx, player.health == (DUNGEON_PLAYER_MAX_HP - TEST_PLAYER_SAMPLE_DAMAGE));

    TEST_CHECK_OK(ctx, dungeon_player_heal(&player, TEST_PLAYER_SAMPLE_HEAL));
    TEST_CHECK_TRUE(ctx, player.health == (DUNGEON_PLAYER_MAX_HP - TEST_PLAYER_SAMPLE_DAMAGE + TEST_PLAYER_SAMPLE_HEAL));

    TEST_CHECK_OK(ctx, dungeon_player_heal(&player, DUNGEON_PLAYER_MAX_HP));
    TEST_CHECK_TRUE(ctx, player.health == DUNGEON_PLAYER_MAX_HP);

    TEST_CHECK_FALSE(ctx, player.is_attacking);
    TEST_CHECK_OK(ctx, dungeon_player_start_attack(&player));
    TEST_CHECK_TRUE(ctx, player.is_attacking);
    TEST_CHECK_U32_EQ(ctx, dungeon_player_get_combo(&player), DUNGEON_COMBO_STEP_FIRST);
    TEST_CHECK_RESULT(ctx, dungeon_player_start_attack(&player), ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);

    Vec3 hitbox_center;
    float hitbox_radius = DUNGEON_F32_ZERO;
    TEST_CHECK_OK(ctx, dungeon_player_get_attack_hitbox(&player, TEST_PLAYER_SAMPLE_REACH, &hitbox_center, &hitbox_radius));
    TEST_CHECK_TRUE(ctx, hitbox_radius > DUNGEON_F32_ZERO);

    TEST_CHECK_OK(ctx, dungeon_player_update(&player, DUNGEON_PLAYER_SWING_DURATION + DUNGEON_PLAYER_ATTACK_COOLDOWN));
    TEST_CHECK_FALSE(ctx, player.is_attacking);

    TEST_CHECK_OK(ctx, dungeon_player_start_attack(&player));
    TEST_CHECK_U32_EQ(ctx, dungeon_player_get_combo(&player), DUNGEON_COMBO_STEP_SECOND);

    TEST_CHECK_OK(ctx, dungeon_player_update(&player, DUNGEON_PLAYER_SWING_DURATION + DUNGEON_PLAYER_ATTACK_COOLDOWN));
    TEST_CHECK_OK(ctx, dungeon_player_start_attack(&player));
    TEST_CHECK_U32_EQ(ctx, dungeon_player_get_combo(&player), DUNGEON_COMBO_STEP_FINISHER);

    TEST_CHECK_OK(ctx, dungeon_player_update(&player, DUNGEON_COMBO_WINDOW_SECONDS + DUNGEON_F32_ONE));
    TEST_CHECK_U32_EQ(ctx, dungeon_player_get_combo(&player), DUNGEON_COMBO_STEP_FIRST);
}

static void test_dungeon_player_invalid_args(TestCaseContext *ctx)
{
    DungeonPlayer player = {0};
    DungeonMatrix matrix = {0};
    Vec3 pos = vec3_create(DUNGEON_F32_ZERO, DUNGEON_F32_ZERO, DUNGEON_F32_ZERO);
    float radius = DUNGEON_F32_ZERO;

    TEST_CHECK_RESULT(ctx, dungeon_player_init(NULL, pos), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_player_move(NULL, &matrix, DUNGEON_F32_ZERO, DUNGEON_F32_ZERO, TEST_PLAYER_DELTA_TIME), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_player_move(&player, NULL, DUNGEON_F32_ZERO, DUNGEON_F32_ZERO, TEST_PLAYER_DELTA_TIME), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_player_start_attack(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_player_update(NULL, TEST_PLAYER_DELTA_TIME), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_player_take_damage(NULL, TEST_PLAYER_SAMPLE_DAMAGE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_player_heal(NULL, TEST_PLAYER_SAMPLE_HEAL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_player_get_attack_hitbox(NULL, TEST_PLAYER_SAMPLE_REACH, &pos, &radius), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_dungeon_player_cases[] = {
    {TEST_CASE_DUNGEON_PLAYER_MOVE_COLLISION, test_dungeon_player_movement_and_collision},
    {TEST_CASE_DUNGEON_PLAYER_COMBAT_HEALTH, test_dungeon_player_combat_and_health},
    {TEST_CASE_DUNGEON_PLAYER_INVALID_ARGS, test_dungeon_player_invalid_args}};

void test_dungeon_player_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_DUNGEON_PLAYER_SUITE_NAME;
    suite.cases = k_dungeon_player_cases;
    suite.case_count = sizeof(k_dungeon_player_cases) / sizeof(k_dungeon_player_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}