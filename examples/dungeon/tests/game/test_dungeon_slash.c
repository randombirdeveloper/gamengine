#include "game/test_dungeon_slash.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/dungeon_defs.h"
#include "game/dungeon_slash.h"
#include "game/dungeon_sprite_defs.h"
#include "game/test_dungeon_slash_defs.h"

static void test_dungeon_slash_nominal_render(TestCaseContext *ctx)
{
    uint32_t pixels[TEST_SLASH_FB_PIXELS] = {0};
    EngineResult result = dungeon_slash_render(
        pixels,
        TEST_SLASH_FB_WIDTH,
        TEST_SLASH_FB_HEIGHT,
        TEST_SLASH_PLAYER_X,
        TEST_SLASH_PLAYER_Y,
        TEST_SLASH_CAM_X,
        TEST_SLASH_CAM_Y,
        DUNGEON_DIR_EAST,
        DUNGEON_WEAPON_TIER_SWORD,
        DUNGEON_COMBO_STEP_FIRST,
        TEST_SLASH_SWING_TIMER,
        TEST_SLASH_SWING_DURATION,
        DUNGEON_PAL_TRANSPARENT);
    TEST_CHECK_OK(ctx, result);

    uint32_t colored_count = DUNGEON_U32_ZERO;
    for (uint32_t i = DUNGEON_U32_ZERO; i < TEST_SLASH_FB_PIXELS; i += DUNGEON_U32_ONE) {
        if (pixels[i] != DUNGEON_PAL_TRANSPARENT) {
            colored_count += DUNGEON_U32_ONE;
        }
    }
    TEST_CHECK_TRUE(ctx, colored_count > DUNGEON_U32_ZERO);
}

static void test_dungeon_slash_combos_and_weapons(TestCaseContext *ctx)
{
    uint32_t pixels[TEST_SLASH_FB_PIXELS] = {0};

    EngineResult dagger_res = dungeon_slash_render(
        pixels,
        TEST_SLASH_FB_WIDTH,
        TEST_SLASH_FB_HEIGHT,
        TEST_SLASH_PLAYER_X,
        TEST_SLASH_PLAYER_Y,
        TEST_SLASH_CAM_X,
        TEST_SLASH_CAM_Y,
        DUNGEON_DIR_WEST,
        DUNGEON_WEAPON_TIER_DAGGER,
        DUNGEON_COMBO_STEP_FIRST,
        TEST_SLASH_SWING_TIMER,
        TEST_SLASH_SWING_DURATION,
        DUNGEON_PAL_TRANSPARENT);
    TEST_CHECK_OK(ctx, dagger_res);

    EngineResult combo2_res = dungeon_slash_render(
        pixels,
        TEST_SLASH_FB_WIDTH,
        TEST_SLASH_FB_HEIGHT,
        TEST_SLASH_PLAYER_X,
        TEST_SLASH_PLAYER_Y,
        TEST_SLASH_CAM_X,
        TEST_SLASH_CAM_Y,
        DUNGEON_DIR_SOUTH,
        DUNGEON_WEAPON_TIER_SWORD,
        DUNGEON_COMBO_STEP_SECOND,
        TEST_SLASH_SWING_TIMER,
        TEST_SLASH_SWING_DURATION,
        DUNGEON_PAL_WHITE);
    TEST_CHECK_OK(ctx, combo2_res);

    EngineResult finisher_res = dungeon_slash_render(
        pixels,
        TEST_SLASH_FB_WIDTH,
        TEST_SLASH_FB_HEIGHT,
        TEST_SLASH_PLAYER_X,
        TEST_SLASH_PLAYER_Y,
        TEST_SLASH_CAM_X,
        TEST_SLASH_CAM_Y,
        DUNGEON_DIR_NORTH,
        DUNGEON_WEAPON_TIER_SWORD,
        DUNGEON_COMBO_STEP_FINISHER,
        TEST_SLASH_SWING_TIMER,
        TEST_SLASH_SWING_DURATION,
        DUNGEON_PAL_TRANSPARENT);
    TEST_CHECK_OK(ctx, finisher_res);
}

static void test_dungeon_slash_invalid_args(TestCaseContext *ctx)
{
    uint32_t pixels[TEST_SLASH_FB_PIXELS] = {0};

    TEST_CHECK_RESULT(ctx, dungeon_slash_render(NULL, TEST_SLASH_FB_WIDTH, TEST_SLASH_FB_HEIGHT, TEST_SLASH_PLAYER_X, TEST_SLASH_PLAYER_Y, TEST_SLASH_CAM_X, TEST_SLASH_CAM_Y, DUNGEON_DIR_EAST, DUNGEON_WEAPON_TIER_SWORD, DUNGEON_COMBO_STEP_FIRST, TEST_SLASH_SWING_TIMER, TEST_SLASH_SWING_DURATION, DUNGEON_PAL_TRANSPARENT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_slash_render(pixels, DUNGEON_SLASH_U0, TEST_SLASH_FB_HEIGHT, TEST_SLASH_PLAYER_X, TEST_SLASH_PLAYER_Y, TEST_SLASH_CAM_X, TEST_SLASH_CAM_Y, DUNGEON_DIR_EAST, DUNGEON_WEAPON_TIER_SWORD, DUNGEON_COMBO_STEP_FIRST, TEST_SLASH_SWING_TIMER, TEST_SLASH_SWING_DURATION, DUNGEON_PAL_TRANSPARENT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_slash_render(pixels, TEST_SLASH_FB_WIDTH, DUNGEON_SLASH_U0, TEST_SLASH_PLAYER_X, TEST_SLASH_PLAYER_Y, TEST_SLASH_CAM_X, TEST_SLASH_CAM_Y, DUNGEON_DIR_EAST, DUNGEON_WEAPON_TIER_SWORD, DUNGEON_COMBO_STEP_FIRST, TEST_SLASH_SWING_TIMER, TEST_SLASH_SWING_DURATION, DUNGEON_PAL_TRANSPARENT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_dungeon_slash_cases[] = {
    {TEST_CASE_DUNGEON_SLASH_NOMINAL, test_dungeon_slash_nominal_render},
    {TEST_CASE_DUNGEON_SLASH_COMBOS, test_dungeon_slash_combos_and_weapons},
    {TEST_CASE_DUNGEON_SLASH_INVALID, test_dungeon_slash_invalid_args}};

void test_dungeon_slash_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_DUNGEON_SLASH_SUITE_NAME;
    suite.cases = k_dungeon_slash_cases;
    suite.case_count = sizeof(k_dungeon_slash_cases) / sizeof(k_dungeon_slash_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}