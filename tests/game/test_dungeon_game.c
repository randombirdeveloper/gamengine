#include "game/test_dungeon_game.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"
#include "game/dungeon_defs.h"
#include "game/dungeon_game.h"
#include "game/test_dungeon_game_defs.h"

static EngineResult dungeon_game_oom_op(Allocator *allocator, void *user_data)
{
    (void)user_data;
    DungeonGame *game = NULL;
    EngineResult status = dungeon_game_create(allocator, TEST_GAME_INIT_SEED, &game);
    if (status == ENGINE_RESULT_OK) {
        status = dungeon_game_destroy(game);
    }
    return status;
}

static void test_dungeon_game_lifecycle_and_restart(TestCaseContext *ctx)
{
    DungeonGame *game = NULL;
    TEST_CHECK_OK(ctx, dungeon_game_create(ctx->allocator, TEST_GAME_INIT_SEED, &game));
    TEST_CHECK_NOT_NULL(ctx, game);
    TEST_CHECK_U32_EQ(ctx, dungeon_game_get_state(game), DUNGEON_STATE_PLAYING);
    TEST_CHECK_NOT_NULL(ctx, dungeon_game_get_player(game));
    TEST_CHECK_NOT_NULL(ctx, dungeon_game_get_matrix(game));
    TEST_CHECK_NOT_NULL(ctx, dungeon_game_get_enemies(game));
    TEST_CHECK_NOT_NULL(ctx, dungeon_game_get_minimap(game));
    TEST_CHECK_NOT_NULL(ctx, dungeon_game_get_inventory(game));
    TEST_CHECK_NOT_NULL(ctx, dungeon_game_get_menu(game));
    TEST_CHECK_NOT_NULL(ctx, dungeon_game_get_menu_const(game));
    TEST_CHECK_FALSE(ctx, dungeon_game_is_paused(game));

    TEST_CHECK_OK(ctx, dungeon_game_restart(game, TEST_GAME_NEW_SEED));
    TEST_CHECK_TRUE(ctx, game->playthrough_seed == TEST_GAME_NEW_SEED);
    TEST_CHECK_U32_EQ(ctx, dungeon_game_get_state(game), DUNGEON_STATE_PLAYING);

    TEST_CHECK_OK(ctx, dungeon_game_destroy(game));
}

static void test_dungeon_game_input_and_combat(TestCaseContext *ctx)
{
    DungeonGame *game = NULL;
    TEST_CHECK_OK(ctx, dungeon_game_create(ctx->allocator, TEST_GAME_INIT_SEED, &game));

    InputDeviceState input_state = {0};
    input_state.current_keys[PLATFORM_SCANCODE_SPACE] = BYTE_MASK_ALL;
    input_state.previous_keys[PLATFORM_SCANCODE_SPACE] = BYTE_ZERO;

    TEST_CHECK_OK(ctx, dungeon_game_handle_input(game, &input_state));
    TEST_CHECK_OK(ctx, dungeon_game_update(game, TEST_GAME_DELTA_TIME));

    TEST_CHECK_OK(ctx, dungeon_inventory_add_gold(&game->inventory, DUNGEON_UPGRADE_COST_SWORD));
    TEST_CHECK_OK(ctx, dungeon_game_interact(game));
    TEST_CHECK_U32_EQ(ctx, game->inventory.weapon.tier, DUNGEON_WEAPON_TIER_SWORD);

    TEST_CHECK_OK(ctx, dungeon_game_destroy(game));
}

static void test_dungeon_game_invalid_and_oom(TestCaseContext *ctx)
{
    DungeonGame *game = NULL;
    InputDeviceState input = {0};

    TEST_CHECK_RESULT(ctx, dungeon_game_create(NULL, TEST_GAME_INIT_SEED, &game), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_game_create(ctx->allocator, TEST_GAME_INIT_SEED, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_game_destroy(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_game_restart(NULL, TEST_GAME_NEW_SEED), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_game_handle_input(NULL, &input), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_game_handle_input(game, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_game_update(NULL, TEST_GAME_DELTA_TIME), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_game_interact(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_NULL(ctx, dungeon_game_get_player(NULL));
    TEST_CHECK_NULL(ctx, dungeon_game_get_matrix(NULL));
    TEST_CHECK_NULL(ctx, dungeon_game_get_enemies(NULL));
    TEST_CHECK_NULL(ctx, dungeon_game_get_minimap(NULL));
    TEST_CHECK_NULL(ctx, dungeon_game_get_inventory(NULL));
    TEST_CHECK_NULL(ctx, dungeon_game_get_menu(NULL));
    TEST_CHECK_NULL(ctx, dungeon_game_get_menu_const(NULL));
    TEST_CHECK_FALSE(ctx, dungeon_game_is_paused(NULL));
    TEST_CHECK_U32_EQ(ctx, dungeon_game_get_state(NULL), DUNGEON_STATE_GAME_OVER);

    fixture_memory_run_oom_sweep(ctx, dungeon_game_oom_op, NULL, TEST_GAME_OOM_MAX_CALLS);
}

static const TestCaseDesc k_dungeon_game_cases[] = {
    {TEST_CASE_DUNGEON_GAME_LIFECYCLE, test_dungeon_game_lifecycle_and_restart},
    {TEST_CASE_DUNGEON_GAME_INPUT_COMBAT, test_dungeon_game_input_and_combat},
    {TEST_CASE_DUNGEON_GAME_INVALID_OOM, test_dungeon_game_invalid_and_oom}};

void test_dungeon_game_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_DUNGEON_GAME_SUITE_NAME;
    suite.cases = k_dungeon_game_cases;
    suite.case_count = sizeof(k_dungeon_game_cases) / sizeof(k_dungeon_game_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
