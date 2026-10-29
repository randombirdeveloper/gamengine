#include "editor/test_editor_font.h"
#include <string.h>
#include "core/core_defs.h"
#include "editor/editor_font.h"
#include "editor/test_editor_font_defs.h"
#include "framework/test_assertions.h"

static void test_editor_font_char_and_string(TestCaseContext *ctx)
{
    uint32_t pixels[TEST_EDITOR_FONT_BUF_WIDTH * TEST_EDITOR_FONT_BUF_HEIGHT] = {0};
    editor_font_draw_char(pixels, TEST_EDITOR_FONT_BUF_WIDTH, TEST_EDITOR_FONT_BUF_HEIGHT, TEST_EDITOR_FONT_CHAR_A, TEST_EDITOR_FONT_ZERO_I32, TEST_EDITOR_FONT_ZERO_I32, TEST_EDITOR_FONT_COLOR, TEST_EDITOR_FONT_ONE_I32);
    bool has_pixel = false;
    for (size_t i = TEST_EDITOR_FONT_ZERO_SZ; i < (TEST_EDITOR_FONT_BUF_WIDTH * TEST_EDITOR_FONT_BUF_HEIGHT); i += TEST_EDITOR_FONT_ONE_SZ) {
        if (pixels[i] == TEST_EDITOR_FONT_COLOR) {
            has_pixel = true;
            break;
        }
    }
    TEST_CHECK_TRUE(ctx, has_pixel);

    memset(pixels, (int)TEST_EDITOR_FONT_ZERO_U32, sizeof(pixels));
    editor_font_draw_string(pixels, TEST_EDITOR_FONT_BUF_WIDTH, TEST_EDITOR_FONT_BUF_HEIGHT, TEST_EDITOR_FONT_STR_TEST, TEST_EDITOR_FONT_ZERO_I32, TEST_EDITOR_FONT_ZERO_I32, TEST_EDITOR_FONT_COLOR, TEST_EDITOR_FONT_ONE_I32);
    has_pixel = false;
    for (size_t i = TEST_EDITOR_FONT_ZERO_SZ; i < (TEST_EDITOR_FONT_BUF_WIDTH * TEST_EDITOR_FONT_BUF_HEIGHT); i += TEST_EDITOR_FONT_ONE_SZ) {
        if (pixels[i] == TEST_EDITOR_FONT_COLOR) {
            has_pixel = true;
            break;
        }
    }
    TEST_CHECK_TRUE(ctx, has_pixel);
}

static void test_editor_font_uint32_and_width(TestCaseContext *ctx)
{
    uint32_t pixels[TEST_EDITOR_FONT_BUF_WIDTH * TEST_EDITOR_FONT_BUF_HEIGHT] = {0};
    editor_font_draw_uint32(pixels, TEST_EDITOR_FONT_BUF_WIDTH, TEST_EDITOR_FONT_BUF_HEIGHT, TEST_EDITOR_FONT_TEST_VAL, TEST_EDITOR_FONT_ZERO_I32, TEST_EDITOR_FONT_ZERO_I32, TEST_EDITOR_FONT_COLOR, TEST_EDITOR_FONT_ONE_I32);
    bool has_pixel = false;
    for (size_t i = TEST_EDITOR_FONT_ZERO_SZ; i < (TEST_EDITOR_FONT_BUF_WIDTH * TEST_EDITOR_FONT_BUF_HEIGHT); i += TEST_EDITOR_FONT_ONE_SZ) {
        if (pixels[i] == TEST_EDITOR_FONT_COLOR) {
            has_pixel = true;
            break;
        }
    }
    TEST_CHECK_TRUE(ctx, has_pixel);

    int32_t w = editor_font_string_width(TEST_EDITOR_FONT_STR_TEST, TEST_EDITOR_FONT_ONE_I32);
    TEST_CHECK_TRUE(ctx, w > TEST_EDITOR_FONT_ZERO_I32);
    int32_t w_null = editor_font_string_width(NULL, TEST_EDITOR_FONT_ONE_I32);
    TEST_CHECK_I64_EQ(ctx, (int64_t)w_null, TEST_EDITOR_FONT_ZERO_I64);
}

static void test_editor_font_null_guards(TestCaseContext *ctx)
{
    editor_font_draw_char(NULL, TEST_EDITOR_FONT_BUF_WIDTH, TEST_EDITOR_FONT_BUF_HEIGHT, TEST_EDITOR_FONT_CHAR_A, TEST_EDITOR_FONT_ZERO_I32, TEST_EDITOR_FONT_ZERO_I32, TEST_EDITOR_FONT_COLOR, TEST_EDITOR_FONT_ONE_I32);
    editor_font_draw_string(NULL, TEST_EDITOR_FONT_BUF_WIDTH, TEST_EDITOR_FONT_BUF_HEIGHT, TEST_EDITOR_FONT_STR_TEST, TEST_EDITOR_FONT_ZERO_I32, TEST_EDITOR_FONT_ZERO_I32, TEST_EDITOR_FONT_COLOR, TEST_EDITOR_FONT_ONE_I32);
    editor_font_draw_uint32(NULL, TEST_EDITOR_FONT_BUF_WIDTH, TEST_EDITOR_FONT_BUF_HEIGHT, TEST_EDITOR_FONT_ZERO_U32, TEST_EDITOR_FONT_ZERO_I32, TEST_EDITOR_FONT_ZERO_I32, TEST_EDITOR_FONT_COLOR, TEST_EDITOR_FONT_ONE_I32);
    TEST_CHECK_TRUE(ctx, true);
}

static const TestCaseDesc FONT_TEST_CASES[] = {
    { TEST_CASE_EDITOR_FONT_CHAR_STRING, test_editor_font_char_and_string },
    { TEST_CASE_EDITOR_FONT_UINT_WIDTH, test_editor_font_uint32_and_width },
    { TEST_CASE_EDITOR_FONT_NULL_GUARDS, test_editor_font_null_guards }
};

void test_editor_font_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_EDITOR_FONT_SUITE_NAME;
    suite.cases = FONT_TEST_CASES;
    suite.case_count = sizeof(FONT_TEST_CASES) / sizeof(FONT_TEST_CASES[INDEX_FIRST]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
