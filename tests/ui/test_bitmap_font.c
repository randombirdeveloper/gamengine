#include "ui/test_bitmap_font.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "ui/bitmap_font.h"
#include "ui/test_bitmap_font_defs.h"

static void test_font_nominal_draw_and_width(TestCaseContext *ctx)
{
    uint32_t pixels[TEST_FONT_BUFFER_W * TEST_FONT_BUFFER_H];
    memset(pixels, (int)U32_ZERO, sizeof(pixels));

    bitmap_font_draw_string(pixels, TEST_FONT_BUFFER_W, TEST_FONT_BUFFER_H,
                             TEST_FONT_SAMPLE_STR, TEST_FONT_POS_X, TEST_FONT_POS_Y,
                             TEST_FONT_COLOR, BITMAP_FONT_SCALE_ONE);

    int32_t width = bitmap_font_string_width(TEST_FONT_SAMPLE_STR, BITMAP_FONT_SCALE_ONE);
    TEST_CHECK_TRUE(ctx, width > (int32_t)U32_ZERO);

    bool drawn_any = false;
    size_t total = (size_t)TEST_FONT_BUFFER_W * (size_t)TEST_FONT_BUFFER_H;
    for (size_t idx = SIZE_ZERO; idx < total; idx += SIZE_ONE) {
        if (pixels[idx] == TEST_FONT_COLOR) {
            drawn_any = true;
            break;
        }
    }
    TEST_CHECK_TRUE(ctx, drawn_any);
}

static void test_font_null_and_bounds_guards(TestCaseContext *ctx)
{
    uint32_t pixels[TEST_FONT_BUFFER_W * TEST_FONT_BUFFER_H];
    memset(pixels, (int)U32_ZERO, sizeof(pixels));

    bitmap_font_draw_string(NULL, TEST_FONT_BUFFER_W, TEST_FONT_BUFFER_H,
                             TEST_FONT_SAMPLE_STR, TEST_FONT_POS_X, TEST_FONT_POS_Y,
                             TEST_FONT_COLOR, BITMAP_FONT_SCALE_ONE);
    bitmap_font_draw_string(pixels, TEST_FONT_BUFFER_W, TEST_FONT_BUFFER_H,
                             NULL, TEST_FONT_POS_X, TEST_FONT_POS_Y,
                             TEST_FONT_COLOR, BITMAP_FONT_SCALE_ONE);
    bitmap_font_draw_string(pixels, TEST_FONT_BUFFER_W, TEST_FONT_BUFFER_H,
                             TEST_FONT_SAMPLE_STR, TEST_FONT_POS_X, TEST_FONT_POS_Y,
                             TEST_FONT_COLOR, (int32_t)U32_ZERO);

    TEST_CHECK_U32_EQ(ctx, (uint32_t)bitmap_font_string_width(NULL, BITMAP_FONT_SCALE_ONE), U32_ZERO);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)bitmap_font_string_width(TEST_FONT_SAMPLE_STR, (int32_t)U32_ZERO), U32_ZERO);
}

static void test_font_draw_uint32(TestCaseContext *ctx)
{
    uint32_t pixels[TEST_FONT_BUFFER_W * TEST_FONT_BUFFER_H];
    memset(pixels, (int)U32_ZERO, sizeof(pixels));

    bitmap_font_draw_uint32(pixels, TEST_FONT_BUFFER_W, TEST_FONT_BUFFER_H,
                             TEST_FONT_SAMPLE_VAL, TEST_FONT_POS_X, TEST_FONT_POS_Y,
                             TEST_FONT_COLOR, BITMAP_FONT_SCALE_ONE);

    bool drawn_any = false;
    size_t total = (size_t)TEST_FONT_BUFFER_W * (size_t)TEST_FONT_BUFFER_H;
    for (size_t idx = SIZE_ZERO; idx < total; idx += SIZE_ONE) {
        if (pixels[idx] == TEST_FONT_COLOR) {
            drawn_any = true;
            break;
        }
    }
    TEST_CHECK_TRUE(ctx, drawn_any);

    bitmap_font_draw_uint32(pixels, TEST_FONT_BUFFER_W, TEST_FONT_BUFFER_H,
                             U32_ZERO, TEST_FONT_POS_X, TEST_FONT_POS_Y,
                             TEST_FONT_COLOR, BITMAP_FONT_SCALE_ONE);
}

static const TestCaseDesc FONT_TEST_CASES[] = {
    { TEST_FONT_CASE_NOMINAL, test_font_nominal_draw_and_width },
    { TEST_FONT_CASE_BOUNDS, test_font_null_and_bounds_guards },
    { TEST_FONT_CASE_UINT, test_font_draw_uint32 }
};

void test_bitmap_font_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_FONT_SUITE_NAME;
    suite.cases = FONT_TEST_CASES;
    suite.case_count = sizeof(FONT_TEST_CASES) / sizeof(FONT_TEST_CASES[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
