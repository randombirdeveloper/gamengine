#include "editor/test_editor_view.h"
#include <string.h>
#include "core/core_defs.h"
#include "editor/editor_context.h"
#include "editor/editor_view.h"
#include "editor/test_editor_view_defs.h"
#include "framework/test_assertions.h"

static void test_editor_view_lifecycle_and_resize(TestCaseContext *ctx)
{
    EditorView *view = NULL;
    TEST_CHECK_OK(ctx, editor_view_create(ctx->allocator, TEST_VIEW_FB_WIDTH, TEST_VIEW_FB_HEIGHT, &view));
    TEST_CHECK_NOT_NULL(ctx, view);
    TEST_CHECK_U32_EQ(ctx, editor_view_get_width(view), TEST_VIEW_FB_WIDTH);
    TEST_CHECK_U32_EQ(ctx, editor_view_get_height(view), TEST_VIEW_FB_HEIGHT);

    TEST_CHECK_OK(ctx, editor_view_resize(view, TEST_VIEW_FB_RESIZED_WIDTH, TEST_VIEW_FB_RESIZED_HEIGHT));
    TEST_CHECK_U32_EQ(ctx, editor_view_get_width(view), TEST_VIEW_FB_RESIZED_WIDTH);
    TEST_CHECK_U32_EQ(ctx, editor_view_get_height(view), TEST_VIEW_FB_RESIZED_HEIGHT);

    TEST_CHECK_OK(ctx, editor_view_destroy(view));
}

static void test_editor_view_render(TestCaseContext *ctx)
{
    EditorView *view = NULL;
    EditorContext context;
    memset(&context, 0, sizeof(EditorContext));
    TEST_CHECK_OK(ctx, editor_context_init(&context, ctx->allocator));
    TEST_CHECK_OK(ctx, editor_view_create(ctx->allocator, TEST_VIEW_FB_WIDTH, TEST_VIEW_FB_HEIGHT, &view));

    uint32_t *pixels = NULL;
    size_t size = (size_t)TEST_VIEW_FB_PIXELS * sizeof(uint32_t);
    TEST_CHECK_OK(ctx, allocator_alloc_zeroed(ctx->allocator, size, sizeof(uint32_t), (void **)&pixels));
    TEST_CHECK_NOT_NULL(ctx, pixels);

    TEST_CHECK_OK(ctx, editor_view_render(view, &context, pixels, TEST_VIEW_FB_WIDTH, TEST_VIEW_FB_HEIGHT));

    uint32_t non_zero_count = TEST_VIEW_ZERO_U32;
    for (size_t i = 0; i < TEST_VIEW_FB_PIXELS; ++i) {
        if (pixels[i] != TEST_VIEW_ZERO_U32) {
            non_zero_count++;
        }
    }
    TEST_CHECK_TRUE(ctx, non_zero_count > TEST_VIEW_ZERO_U32);

    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, pixels, size));
    TEST_CHECK_OK(ctx, editor_view_destroy(view));
}

static void test_editor_view_invalid_arguments(TestCaseContext *ctx)
{
    EditorView *view = NULL;
    TEST_CHECK_RESULT(ctx, editor_view_create(NULL, TEST_VIEW_FB_WIDTH, TEST_VIEW_FB_HEIGHT, &view), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_view_create(ctx->allocator, TEST_VIEW_FB_WIDTH, TEST_VIEW_FB_HEIGHT, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_view_create(ctx->allocator, TEST_VIEW_ZERO_U32, TEST_VIEW_FB_HEIGHT, &view), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_view_destroy(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_view_resize(NULL, TEST_VIEW_FB_WIDTH, TEST_VIEW_FB_HEIGHT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_view_render(NULL, NULL, NULL, TEST_VIEW_ZERO_U32, TEST_VIEW_ZERO_U32), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_U32_EQ(ctx, editor_view_get_width(NULL), TEST_VIEW_ZERO_U32);
    TEST_CHECK_U32_EQ(ctx, editor_view_get_height(NULL), TEST_VIEW_ZERO_U32);
}

static const TestCaseDesc VIEW_TEST_CASES[] = {
    { TEST_CASE_EDITOR_VIEW_LIFECYCLE, test_editor_view_lifecycle_and_resize },
    { TEST_CASE_EDITOR_VIEW_RENDER, test_editor_view_render },
    { TEST_CASE_EDITOR_VIEW_INVALID, test_editor_view_invalid_arguments }
};

void test_editor_view_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_EDITOR_VIEW_SUITE_NAME;
    suite.cases = VIEW_TEST_CASES;
    suite.case_count = sizeof(VIEW_TEST_CASES) / sizeof(VIEW_TEST_CASES[INDEX_FIRST]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
