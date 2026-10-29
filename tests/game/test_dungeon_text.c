#include "game/test_dungeon_text.h"
#include <stddef.h>
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/dungeon_defs.h"
#include "game/dungeon_text.h"
#include "game/test_dungeon_text_defs.h"

static void test_text_lifecycle_and_float(TestCaseContext *ctx)
{
    DungeonFloatingTextPool pool;
    TEST_CHECK_OK(ctx, dungeon_text_init(&pool));
    TEST_CHECK_U32_EQ(ctx, dungeon_text_get_alive_count(&pool), 0U);

    TEST_CHECK_OK(ctx, dungeon_text_spawn(
        &pool,
        TEST_TEXT_SPAWN_X,
        TEST_TEXT_SPAWN_Y,
        TEST_TEXT_VALUE_DAMAGE,
        DUNGEON_HEX_TEXT_DAMAGE));

    TEST_CHECK_U32_EQ(ctx, dungeon_text_get_alive_count(&pool), 1U);

    float initial_y = pool.texts[0].y;
    TEST_CHECK_OK(ctx, dungeon_text_update(&pool, TEST_TEXT_UPDATE_STEP));
    TEST_CHECK_TRUE(ctx, pool.texts[0].y < initial_y);

    TEST_CHECK_OK(ctx, dungeon_text_update(&pool, TEST_TEXT_UPDATE_EXPIRE));
    TEST_CHECK_U32_EQ(ctx, dungeon_text_get_alive_count(&pool), 0U);
}

static void test_text_render_and_wrapping(TestCaseContext *ctx)
{
    DungeonFloatingTextPool pool;
    TEST_CHECK_OK(ctx, dungeon_text_init(&pool));

    TEST_CHECK_OK(ctx, dungeon_text_spawn(
        &pool,
        (float)(TEST_TEXT_SCREEN_W / 2U),
        (float)(TEST_TEXT_SCREEN_H / 2U),
        TEST_TEXT_VALUE_DAMAGE,
        DUNGEON_HEX_TEXT_CRIT));

    uint32_t pixels[TEST_TEXT_SCREEN_SIZE] = {0};
    TEST_CHECK_OK(ctx, dungeon_text_render(
        &pool,
        pixels,
        TEST_TEXT_SCREEN_W,
        TEST_TEXT_SCREEN_H,
        0.0f,
        0.0f));

    uint32_t drawn_pixels = 0U;
    for (uint32_t i = 0U; i < TEST_TEXT_SCREEN_SIZE; ++i) {
        if (pixels[i] == DUNGEON_HEX_TEXT_CRIT) {
            drawn_pixels += 1U;
        }
    }
    TEST_CHECK_TRUE(ctx, drawn_pixels > 0U);
}

static void test_text_invalid_args(TestCaseContext *ctx)
{
    uint32_t pixels[16] = {0};
    TEST_CHECK_RESULT(ctx, dungeon_text_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_text_spawn(NULL, 0.0f, 0.0f, 10U, 0U), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_text_update(NULL, 0.1f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_text_render(NULL, pixels, 4U, 4U, 0.0f, 0.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_U32_EQ(ctx, dungeon_text_get_alive_count(NULL), 0U);

    DungeonFloatingTextPool pool;
    TEST_CHECK_OK(ctx, dungeon_text_init(&pool));
    TEST_CHECK_RESULT(ctx, dungeon_text_update(&pool, -1.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_text_render(&pool, NULL, 4U, 4U, 0.0f, 0.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_text_render(&pool, pixels, 0U, 4U, 0.0f, 0.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_dungeon_text_cases[] = {
    {TEST_CASE_DUNGEON_TEXT_LIFECYCLE, test_text_lifecycle_and_float},
    {TEST_CASE_DUNGEON_TEXT_RENDER, test_text_render_and_wrapping},
    {TEST_CASE_DUNGEON_TEXT_INVALID, test_text_invalid_args}};

void test_dungeon_text_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_DUNGEON_TEXT_SUITE_NAME;
    suite.cases = k_dungeon_text_cases;
    suite.case_count = sizeof(k_dungeon_text_cases) / sizeof(k_dungeon_text_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
