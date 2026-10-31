#include "game/test_dungeon_scene_bridge.h"
#include <string.h>
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"
#include "game/dungeon_defs.h"
#include "game/dungeon_game.h"
#include "game/dungeon_scene_bridge.h"
#include "game/dungeon_scene_bridge_defs.h"
#include "game/test_dungeon_scene_bridge_defs.h"

static void test_bridge_invalid_args(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, dungeon_scene_bridge_apply_text(NULL, TEST_BRIDGE_JSON_SAMPLE, strlen(TEST_BRIDGE_JSON_SAMPLE)), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    DungeonGame *game = NULL;
    TEST_CHECK_OK(ctx, dungeon_game_create(ctx->allocator, TEST_BRIDGE_SEED, &game));
    TEST_CHECK_RESULT(ctx, dungeon_scene_bridge_apply_text(game, NULL, strlen(TEST_BRIDGE_JSON_SAMPLE)), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_scene_bridge_apply_text(game, TEST_BRIDGE_JSON_SAMPLE, 0U), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_scene_bridge_load_vfs(NULL, NULL, string_view_empty(), NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, dungeon_game_destroy(game));
}

static void test_bridge_apply_scene_json(TestCaseContext *ctx)
{
    DungeonGame *game = NULL;
    TEST_CHECK_OK(ctx, dungeon_game_create(ctx->allocator, TEST_BRIDGE_SEED, &game));
    TEST_CHECK_NOT_NULL(ctx, game);

    size_t json_len = strlen(TEST_BRIDGE_JSON_SAMPLE);
    TEST_CHECK_OK(ctx, dungeon_scene_bridge_apply_text(game, TEST_BRIDGE_JSON_SAMPLE, json_len));

    TEST_CHECK_FLOAT_NEAR(ctx, game->player.position.x, DUNGEON_SCENE_CENTER_X + 10.0f, TEST_BRIDGE_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, game->player.position.y, DUNGEON_SCENE_CENTER_Y - (-20.0f), TEST_BRIDGE_EPSILON);
    TEST_CHECK_FALSE(ctx, dungeon_matrix_is_solid_at_world(&game->matrix, game->player.position.x, game->player.position.y));
    TEST_CHECK_U32_EQ(ctx, game->state, DUNGEON_STATE_PLAYING);
    TEST_CHECK_U32_EQ(ctx, game->enemies.enemy_count, DUNGEON_SCENE_U32_THREE);
    TEST_CHECK_U32_EQ(ctx, game->traps.trap_count, DUNGEON_SCENE_U32_ONE);

    TEST_CHECK_OK(ctx, dungeon_game_destroy(game));
}

static const TestCaseDesc k_bridge_cases[] = {
    {TEST_BRIDGE_CASE_INVALID, test_bridge_invalid_args},
    {TEST_BRIDGE_CASE_APPLY, test_bridge_apply_scene_json}};

void test_dungeon_scene_bridge_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_BRIDGE_SUITE_NAME;
    suite.cases = k_bridge_cases;
    suite.case_count = sizeof(k_bridge_cases) / sizeof(k_bridge_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
