#include "game/test_dungeon_lighting.h"
#include <stddef.h>
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/dungeon_defs.h"
#include "game/dungeon_lighting.h"
#include "game/test_dungeon_lighting_defs.h"

static void test_lighting_apply_and_falloff(TestCaseContext *ctx)
{
    uint32_t pixels[TEST_LIGHT_SIZE];
    for (uint32_t i = 0U; i < TEST_LIGHT_SIZE; ++i) {
        pixels[i] = TEST_LIGHT_COLOR_WHITE;
    }

    TEST_CHECK_OK(ctx, dungeon_lighting_apply(
        pixels,
        TEST_LIGHT_W,
        TEST_LIGHT_H,
        TEST_LIGHT_CENTER_X,
        TEST_LIGHT_CENTER_Y,
        TEST_LIGHT_INNER,
        TEST_LIGHT_OUTER,
        TEST_LIGHT_AMBIENT));

    size_t center_idx = ((size_t)TEST_LIGHT_CENTER_Y * (size_t)TEST_LIGHT_W) + (size_t)TEST_LIGHT_CENTER_X;
    uint32_t center_red = (pixels[center_idx] >> DUNGEON_LIGHT_SHIFT_RED) & DUNGEON_LIGHT_CHANNEL_MASK;
    TEST_CHECK_U32_EQ(ctx, center_red, 0xFFU);

    size_t corner_idx = 0U;
    uint32_t corner_red = (pixels[corner_idx] >> DUNGEON_LIGHT_SHIFT_RED) & DUNGEON_LIGHT_CHANNEL_MASK;
    TEST_CHECK_TRUE(ctx, corner_red < 0xFFU);
    TEST_CHECK_TRUE(ctx, corner_red > 0U);
}

static void test_lighting_invalid_args(TestCaseContext *ctx)
{
    uint32_t pixels[16] = {0};
    TEST_CHECK_RESULT(ctx, dungeon_lighting_apply(NULL, 4U, 4U, 2, 2, 1.0f, 3.0f, 0.5f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_lighting_apply(pixels, 0U, 4U, 2, 2, 1.0f, 3.0f, 0.5f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_lighting_apply(pixels, 4U, 0U, 2, 2, 1.0f, 3.0f, 0.5f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_dungeon_lighting_cases[] = {
    {TEST_CASE_DUNGEON_LIGHTING_FALLOFF, test_lighting_apply_and_falloff},
    {TEST_CASE_DUNGEON_LIGHTING_INVALID, test_lighting_invalid_args}};

void test_dungeon_lighting_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_DUNGEON_LIGHTING_SUITE_NAME;
    suite.cases = k_dungeon_lighting_cases;
    suite.case_count = sizeof(k_dungeon_lighting_cases) / sizeof(k_dungeon_lighting_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
