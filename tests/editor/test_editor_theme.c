#include "editor/test_editor_theme.h"
#include <string.h>
#include "editor/editor_theme.h"
#include "editor/test_editor_theme_defs.h"
#include "framework/test_assertions.h"

static void test_theme_fill_rect(TestCaseContext *ctx)
{
    uint32_t *pixels = NULL;
    size_t size = (size_t)TEST_THEME_PIXEL_COUNT * sizeof(uint32_t);
    TEST_CHECK_OK(ctx, allocator_alloc_zeroed(ctx->allocator, size, sizeof(uint32_t), (void **)&pixels));

    editor_theme_fill_rect(pixels, TEST_THEME_FB_WIDTH, TEST_THEME_FB_HEIGHT, TEST_THEME_X, TEST_THEME_Y, TEST_THEME_W, TEST_THEME_H, TEST_THEME_COLOR_TEST);

    size_t inside_idx = (size_t)TEST_THEME_Y * (size_t)TEST_THEME_FB_WIDTH + (size_t)TEST_THEME_X;
    TEST_CHECK_U32_EQ(ctx, pixels[inside_idx], TEST_THEME_COLOR_TEST);

    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, pixels, size));
}

static void test_theme_draw_panel_and_tab(TestCaseContext *ctx)
{
    uint32_t *pixels = NULL;
    size_t size = (size_t)TEST_THEME_PIXEL_COUNT * sizeof(uint32_t);
    TEST_CHECK_OK(ctx, allocator_alloc_zeroed(ctx->allocator, size, sizeof(uint32_t), (void **)&pixels));

    UiRect rect = { (float)TEST_THEME_X, (float)TEST_THEME_Y, (float)TEST_THEME_W, (float)TEST_THEME_H };
    editor_theme_draw_panel_frame(pixels, TEST_THEME_FB_WIDTH, TEST_THEME_FB_HEIGHT, &rect, TEST_THEME_TAB_TITLE, true);
    editor_theme_draw_tab(pixels, TEST_THEME_FB_WIDTH, TEST_THEME_FB_HEIGHT, TEST_THEME_X, TEST_THEME_Y, TEST_THEME_W, TEST_THEME_TAB_TITLE, false);
    editor_theme_draw_input_box(pixels, TEST_THEME_FB_WIDTH, TEST_THEME_FB_HEIGHT, TEST_THEME_X, TEST_THEME_Y, TEST_THEME_W, THEME_INPUT_HEIGHT, TEST_THEME_INP_LABEL, TEST_THEME_INP_VAL);
    editor_theme_draw_foldout_header(pixels, TEST_THEME_FB_WIDTH, TEST_THEME_FB_HEIGHT, TEST_THEME_X, TEST_THEME_Y, TEST_THEME_W, TEST_THEME_TAB_TITLE, true);

    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, pixels, size));
}

static void test_theme_null_guards(TestCaseContext *ctx)
{
    UiRect rect = { (float)TEST_THEME_X, (float)TEST_THEME_Y, (float)TEST_THEME_W, (float)TEST_THEME_H };
    editor_theme_fill_rect(NULL, TEST_THEME_FB_WIDTH, TEST_THEME_FB_HEIGHT, 0, 0, 0, 0, 0U);
    editor_theme_draw_panel_frame(NULL, TEST_THEME_FB_WIDTH, TEST_THEME_FB_HEIGHT, &rect, TEST_THEME_TAB_TITLE, true);
    editor_theme_draw_panel_frame(NULL, TEST_THEME_FB_WIDTH, TEST_THEME_FB_HEIGHT, NULL, NULL, false);
    editor_theme_draw_tab(NULL, TEST_THEME_FB_WIDTH, TEST_THEME_FB_HEIGHT, 0, 0, 0, NULL, false);
    editor_theme_draw_input_box(NULL, TEST_THEME_FB_WIDTH, TEST_THEME_FB_HEIGHT, 0, 0, 0, 0, NULL, NULL);
    editor_theme_draw_foldout_header(NULL, TEST_THEME_FB_WIDTH, TEST_THEME_FB_HEIGHT, 0, 0, 0, NULL, false);
    TEST_CHECK_TRUE(ctx, true);
}

static const TestCaseDesc THEME_TEST_CASES[] = {
    { TEST_CASE_THEME_RECT, test_theme_fill_rect },
    { TEST_CASE_THEME_DRAW, test_theme_draw_panel_and_tab },
    { TEST_CASE_THEME_NULL, test_theme_null_guards }
};

void test_editor_theme_register_suite(TestRunner *runner)
{
    const TestSuiteDesc suite = {
        .suite_name = TEST_EDITOR_THEME_SUITE_NAME,
        .cases = THEME_TEST_CASES,
        .case_count = (size_t)(sizeof(THEME_TEST_CASES) / sizeof(THEME_TEST_CASES[0]))
    };
    test_runner_register_suite(runner, &suite);
}
