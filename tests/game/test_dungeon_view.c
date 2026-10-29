#include "game/test_dungeon_view.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"
#include "game/dungeon_game.h"
#include "game/dungeon_view.h"
#include "game/test_dungeon_view_defs.h"

static EngineResult view_oom_operation(Allocator *allocator, void *user_data)
{
    (void)user_data;
    DungeonView *view = NULL;
    EngineResult status = dungeon_view_create(allocator, TEST_VIEW_WIDTH, TEST_VIEW_HEIGHT, &view);
    if (status == ENGINE_RESULT_OK) {
        status = dungeon_view_destroy(view);
    }
    return status;
}

static void test_view_lifecycle_and_render(TestCaseContext *ctx)
{
    DungeonView *view = NULL;
    DungeonGame *game = NULL;

    TEST_CHECK_OK(ctx, dungeon_view_create(ctx->allocator, TEST_VIEW_WIDTH, TEST_VIEW_HEIGHT, &view));
    TEST_CHECK_NOT_NULL(ctx, view);
    TEST_CHECK_U32_EQ(ctx, dungeon_view_get_width(view), TEST_VIEW_WIDTH);
    TEST_CHECK_U32_EQ(ctx, dungeon_view_get_height(view), TEST_VIEW_HEIGHT);
    TEST_CHECK_NOT_NULL(ctx, dungeon_view_get_pixel_buffer(view));
    TEST_CHECK_NOT_NULL(ctx, dungeon_view_get_pixels_mut(view));

    TEST_CHECK_OK(ctx, dungeon_game_create(ctx->allocator, TEST_VIEW_SEED, &game));
    TEST_CHECK_NOT_NULL(ctx, game);

    TEST_CHECK_OK(ctx, dungeon_view_render(view, game, NULL, TEST_VIEW_DELTA));
    const uint32_t *px = dungeon_view_get_pixel_buffer(view);
    TEST_CHECK_NOT_NULL(ctx, px);

    TEST_CHECK_OK(ctx, dungeon_view_destroy(view));
    TEST_CHECK_OK(ctx, dungeon_game_destroy(game));
}

static void test_view_bounds_and_null_guards(TestCaseContext *ctx)
{
    DungeonView *view = NULL;
    TEST_CHECK_RESULT(ctx, dungeon_view_create(NULL, TEST_VIEW_WIDTH, TEST_VIEW_HEIGHT, &view), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_view_create(ctx->allocator, TEST_VIEW_WIDTH, TEST_VIEW_HEIGHT, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_view_create(ctx->allocator, U32_ZERO, TEST_VIEW_HEIGHT, &view), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_view_create(ctx->allocator, TEST_VIEW_WIDTH, U32_ZERO, &view), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_view_destroy(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_view_render(NULL, NULL, NULL, TEST_VIEW_DELTA), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_NULL(ctx, dungeon_view_get_pixel_buffer(NULL));
    TEST_CHECK_NULL(ctx, dungeon_view_get_pixels_mut(NULL));
    TEST_CHECK_U32_EQ(ctx, dungeon_view_get_width(NULL), U32_ZERO);
    TEST_CHECK_U32_EQ(ctx, dungeon_view_get_height(NULL), U32_ZERO);
}

static void test_view_oom_sweep(TestCaseContext *ctx)
{
    fixture_memory_run_oom_sweep(ctx, view_oom_operation, NULL, TEST_VIEW_OOM_MAX_CALLS);
}

static const TestCaseDesc VIEW_TEST_CASES[] = {
    { TEST_VIEW_CASE_NOMINAL, test_view_lifecycle_and_render },
    { TEST_VIEW_CASE_BOUNDS, test_view_bounds_and_null_guards },
    { TEST_VIEW_CASE_OOM, test_view_oom_sweep }
};

void test_dungeon_view_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_VIEW_SUITE_NAME;
    suite.cases = VIEW_TEST_CASES;
    suite.case_count = sizeof(VIEW_TEST_CASES) / sizeof(VIEW_TEST_CASES[INDEX_FIRST]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
