#include "editor/test_editor_panels_draw.h"
#include <string.h>
#include "core/core_defs.h"
#include "editor/editor_panels_draw.h"
#include "editor/test_editor_panels_draw_defs.h"
#include "framework/test_assertions.h"

static void test_panels_draw_all(TestCaseContext *ctx)
{
    uint32_t pixels[TEST_PANELS_DRAW_BUF_W * TEST_PANELS_DRAW_BUF_H] = {0};
    UiRect rect = {TEST_PANELS_DRAW_RECT_X, TEST_PANELS_DRAW_RECT_Y, TEST_PANELS_DRAW_RECT_W, TEST_PANELS_DRAW_RECT_H};

    editor_panels_draw_hierarchy(pixels, TEST_PANELS_DRAW_BUF_W, TEST_PANELS_DRAW_BUF_H, &rect, TEST_PANELS_DRAW_SELECT_IDX, TEST_PANELS_DRAW_COUNT);
    bool has_px = false;
    for (size_t i = TEST_PANELS_DRAW_ZERO_SZ; i < (TEST_PANELS_DRAW_BUF_W * TEST_PANELS_DRAW_BUF_H); i += TEST_PANELS_DRAW_ONE_SZ) {
        if (pixels[i] != TEST_PANELS_DRAW_ZERO_U32) {
            has_px = true;
            break;
        }
    }
    TEST_CHECK_TRUE(ctx, has_px);

    memset(pixels, (int)TEST_PANELS_DRAW_ZERO_U32, sizeof(pixels));
    editor_panels_draw_inspector(pixels, TEST_PANELS_DRAW_BUF_W, TEST_PANELS_DRAW_BUF_H, &rect, TEST_PANELS_DRAW_SELECT_IDX, EDITOR_MODE_2D);
    editor_panels_draw_inspector(pixels, TEST_PANELS_DRAW_BUF_W, TEST_PANELS_DRAW_BUF_H, &rect, TEST_PANELS_DRAW_SELECT_IDX, EDITOR_MODE_3D);
    editor_panels_draw_assets(pixels, TEST_PANELS_DRAW_BUF_W, TEST_PANELS_DRAW_BUF_H, &rect);
    editor_panels_draw_console(pixels, TEST_PANELS_DRAW_BUF_W, TEST_PANELS_DRAW_BUF_H, &rect);
    editor_panels_draw_cursor(pixels, TEST_PANELS_DRAW_BUF_W, TEST_PANELS_DRAW_BUF_H, TEST_PANELS_DRAW_CURSOR_X, TEST_PANELS_DRAW_CURSOR_Y);
    TEST_CHECK_TRUE(ctx, true);
}

static void test_panels_draw_null_guards(TestCaseContext *ctx)
{
    UiRect rect = {TEST_PANELS_DRAW_RECT_X, TEST_PANELS_DRAW_RECT_Y, TEST_PANELS_DRAW_RECT_W, TEST_PANELS_DRAW_RECT_H};
    editor_panels_draw_hierarchy(NULL, TEST_PANELS_DRAW_BUF_W, TEST_PANELS_DRAW_BUF_H, &rect, TEST_PANELS_DRAW_ZERO_U32, TEST_PANELS_DRAW_ZERO_U32);
    editor_panels_draw_inspector(NULL, TEST_PANELS_DRAW_BUF_W, TEST_PANELS_DRAW_BUF_H, &rect, TEST_PANELS_DRAW_ZERO_U32, EDITOR_MODE_2D);
    editor_panels_draw_assets(NULL, TEST_PANELS_DRAW_BUF_W, TEST_PANELS_DRAW_BUF_H, &rect);
    editor_panels_draw_console(NULL, TEST_PANELS_DRAW_BUF_W, TEST_PANELS_DRAW_BUF_H, &rect);
    editor_panels_draw_cursor(NULL, TEST_PANELS_DRAW_BUF_W, TEST_PANELS_DRAW_BUF_H, TEST_PANELS_DRAW_ZERO_I32, TEST_PANELS_DRAW_ZERO_I32);
    TEST_CHECK_TRUE(ctx, true);
}

static const TestCaseDesc PANELS_TEST_CASES[] = {
    { TEST_CASE_EDITOR_PANELS_DRAW_ALL, test_panels_draw_all },
    { TEST_CASE_EDITOR_PANELS_DRAW_NULL, test_panels_draw_null_guards }
};

void test_editor_panels_draw_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_EDITOR_PANELS_DRAW_SUITE_NAME;
    suite.cases = PANELS_TEST_CASES;
    suite.case_count = sizeof(PANELS_TEST_CASES) / sizeof(PANELS_TEST_CASES[INDEX_FIRST]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
