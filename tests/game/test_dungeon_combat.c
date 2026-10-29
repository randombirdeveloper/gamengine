#include "game/test_dungeon_combat.h"
#include <stddef.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/dungeon_combat.h"
#include "game/test_dungeon_combat_defs.h"

static void test_combat_attack_and_shoot(TestCaseContext *ctx)
{
    DungeonGame *game = NULL;
    TEST_CHECK_OK(ctx, dungeon_game_create(ctx->allocator, TEST_COMBAT_SEED, &game));
    TEST_CHECK_NOT_NULL(ctx, game);

    TEST_CHECK_OK(ctx, dungeon_combat_apply_player_attack(game));
    TEST_CHECK_OK(ctx, dungeon_combat_apply_player_shoot(game));
    TEST_CHECK_U32_EQ(ctx, dungeon_projectile_get_alive_count(&game->projectiles), 1U);

    TEST_CHECK_OK(ctx, dungeon_combat_update(game, TEST_COMBAT_DELTA_SEC));
    TEST_CHECK_OK(ctx, dungeon_game_destroy(game));
}

static void test_combat_invalid_args(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, dungeon_combat_apply_player_attack(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_combat_apply_player_shoot(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_combat_update(NULL, 0.1f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    DungeonGame *game = NULL;
    TEST_CHECK_OK(ctx, dungeon_game_create(ctx->allocator, TEST_COMBAT_SEED, &game));
    TEST_CHECK_RESULT(ctx, dungeon_combat_update(game, -1.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, dungeon_game_destroy(game));
}

static const TestCaseDesc k_dungeon_combat_cases[] = {
    {TEST_CASE_DUNGEON_COMBAT_ATTACK, test_combat_attack_and_shoot},
    {TEST_CASE_DUNGEON_COMBAT_INVALID, test_combat_invalid_args}};

void test_dungeon_combat_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_DUNGEON_COMBAT_SUITE_NAME;
    suite.cases = k_dungeon_combat_cases;
    suite.case_count = sizeof(k_dungeon_combat_cases) / sizeof(k_dungeon_combat_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
