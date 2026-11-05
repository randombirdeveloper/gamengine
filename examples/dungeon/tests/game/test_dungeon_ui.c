#include "game/test_dungeon_ui.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/dungeon_game.h"
#include "game/dungeon_ui.h"
#include "game/test_dungeon_ui_defs.h"
#include "memory/memory_defs.h"

static void test_ui_hud(TestCaseContext *ctx)
{
    DungeonGame *game = NULL;
    TEST_CHECK_OK(ctx, dungeon_game_create(ctx->allocator, TEST_UI_SEED, &game));
    TEST_CHECK_NOT_NULL(ctx, game);

    uint32_t *pixels = NULL;
    TEST_CHECK_OK(ctx, allocator_alloc_zeroed(ctx->allocator, TEST_UI_PIXELS_BYTES, MEMORY_PTR_ALIGNMENT_BYTES, (void **)&pixels));
    TEST_CHECK_NOT_NULL(ctx, pixels);

    dungeon_ui_render_hud(pixels, TEST_UI_WIDTH, TEST_UI_HEIGHT, game);

    bool has_drawn = false;
    size_t count = (size_t)TEST_UI_WIDTH * (size_t)TEST_UI_HEIGHT;
    for (size_t i = INDEX_FIRST; i < count; i += TEST_UI_STEP_ONE) {
        if (pixels[i] != TEST_UI_U32_ZERO) {
            has_drawn = true;
            break;
        }
    }
    TEST_CHECK_TRUE(ctx, has_drawn);

    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, pixels, TEST_UI_PIXELS_BYTES));
    TEST_CHECK_OK(ctx, dungeon_game_destroy(game));
}

static void test_ui_victory(TestCaseContext *ctx)
{
    DungeonGame *game = NULL;
    TEST_CHECK_OK(ctx, dungeon_game_create(ctx->allocator, TEST_UI_SEED, &game));
    TEST_CHECK_NOT_NULL(ctx, game);

    uint32_t *pixels = NULL;
    TEST_CHECK_OK(ctx, allocator_alloc_zeroed(ctx->allocator, TEST_UI_PIXELS_BYTES, MEMORY_PTR_ALIGNMENT_BYTES, (void **)&pixels));
    TEST_CHECK_NOT_NULL(ctx, pixels);

    dungeon_ui_render_victory(pixels, TEST_UI_WIDTH, TEST_UI_HEIGHT, game, TEST_UI_TIME_A);

    bool has_drawn = false;
    size_t count = (size_t)TEST_UI_WIDTH * (size_t)TEST_UI_HEIGHT;
    for (size_t i = INDEX_FIRST; i < count; i += TEST_UI_STEP_ONE) {
        if (pixels[i] != TEST_UI_U32_ZERO) {
            has_drawn = true;
            break;
        }
    }
    TEST_CHECK_TRUE(ctx, has_drawn);

    dungeon_ui_render_victory(pixels, TEST_UI_WIDTH, TEST_UI_HEIGHT, game, TEST_UI_TIME_B);

    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, pixels, TEST_UI_PIXELS_BYTES));
    TEST_CHECK_OK(ctx, dungeon_game_destroy(game));
}

static void test_ui_game_over(TestCaseContext *ctx)
{
    DungeonGame *game = NULL;
    TEST_CHECK_OK(ctx, dungeon_game_create(ctx->allocator, TEST_UI_SEED, &game));
    TEST_CHECK_NOT_NULL(ctx, game);

    uint32_t *pixels = NULL;
    TEST_CHECK_OK(ctx, allocator_alloc_zeroed(ctx->allocator, TEST_UI_PIXELS_BYTES, MEMORY_PTR_ALIGNMENT_BYTES, (void **)&pixels));
    TEST_CHECK_NOT_NULL(ctx, pixels);

    dungeon_ui_render_game_over(pixels, TEST_UI_WIDTH, TEST_UI_HEIGHT, game, TEST_UI_TIME_A);

    bool has_drawn = false;
    size_t count = (size_t)TEST_UI_WIDTH * (size_t)TEST_UI_HEIGHT;
    for (size_t i = INDEX_FIRST; i < count; i += TEST_UI_STEP_ONE) {
        if (pixels[i] != TEST_UI_U32_ZERO) {
            has_drawn = true;
            break;
        }
    }
    TEST_CHECK_TRUE(ctx, has_drawn);

    dungeon_ui_render_game_over(pixels, TEST_UI_WIDTH, TEST_UI_HEIGHT, game, TEST_UI_TIME_B);

    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, pixels, TEST_UI_PIXELS_BYTES));
    TEST_CHECK_OK(ctx, dungeon_game_destroy(game));
}

static void test_ui_bounds_and_null_guards(TestCaseContext *ctx)
{
    uint32_t canary = TEST_UI_CANARY_HEX;
    dungeon_ui_render_hud(&canary, TEST_UI_U32_ZERO, TEST_UI_U32_ZERO, NULL);
    dungeon_ui_render_hud(NULL, TEST_UI_WIDTH, TEST_UI_HEIGHT, NULL);
    dungeon_ui_render_victory(&canary, TEST_UI_U32_ZERO, TEST_UI_U32_ZERO, NULL, TEST_UI_TIME_A);
    dungeon_ui_render_victory(NULL, TEST_UI_WIDTH, TEST_UI_HEIGHT, NULL, TEST_UI_TIME_A);
    dungeon_ui_render_game_over(&canary, TEST_UI_U32_ZERO, TEST_UI_U32_ZERO, NULL, TEST_UI_TIME_A);
    dungeon_ui_render_game_over(NULL, TEST_UI_WIDTH, TEST_UI_HEIGHT, NULL, TEST_UI_TIME_A);
    TEST_CHECK_U32_EQ(ctx, canary, TEST_UI_CANARY_HEX);
}

static const TestCaseDesc UI_TEST_CASES[] = {
    { TEST_UI_CASE_HUD, test_ui_hud },
    { TEST_UI_CASE_VICTORY, test_ui_victory },
    { TEST_UI_CASE_GAMEOVER, test_ui_game_over },
    { TEST_UI_CASE_BOUNDS, test_ui_bounds_and_null_guards }
};

void test_dungeon_ui_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_UI_SUITE_NAME;
    suite.cases = UI_TEST_CASES;
    suite.case_count = sizeof(UI_TEST_CASES) / sizeof(UI_TEST_CASES[INDEX_FIRST]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
