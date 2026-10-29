#include "editor/test_editor_profiler_hud.h"
#include <string.h>
#include "core/core_defs.h"
#include "editor/editor_profiler_hud.h"
#include "editor/test_editor_profiler_hud_defs.h"
#include "framework/test_assertions.h"
#include "math/math_defs.h"

static void test_profiler_hud_init_and_state(TestCaseContext *ctx)
{
    EditorProfilerHud hud;
    EngineResult res = editor_profiler_hud_init(&hud);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FALSE(ctx, editor_profiler_hud_is_visible(&hud));

    res = editor_profiler_hud_set_visible(&hud, true);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, editor_profiler_hud_is_visible(&hud));

    res = editor_profiler_hud_set_visible(&hud, false);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FALSE(ctx, editor_profiler_hud_is_visible(&hud));
}

static void test_profiler_hud_update_and_render(TestCaseContext *ctx)
{
    EditorProfilerHud hud;
    TEST_CHECK_OK(ctx, editor_profiler_hud_init(&hud));
    TEST_CHECK_OK(ctx, editor_profiler_hud_set_visible(&hud, true));

    EngineResult res = editor_profiler_hud_update_frame(
        &hud, TEST_PROFILER_DELTA, TEST_PROFILER_DRAWCALLS,
        TEST_PROFILER_ACTIVE_BYTES, TEST_PROFILER_PEAK_BYTES);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FLOAT_NEAR(ctx, hud.current_fps, 60.0f, 1.0f);
    TEST_CHECK_TRUE(ctx, hud.draw_calls == TEST_PROFILER_DRAWCALLS);
    TEST_CHECK_TRUE(ctx, hud.active_memory_kb == 1024U);
    TEST_CHECK_TRUE(ctx, hud.peak_memory_kb == 2048U);

    uint32_t *pixels = NULL;
    size_t size = (size_t)TEST_PROFILER_FB_PIXELS * sizeof(uint32_t);
    TEST_CHECK_OK(ctx, allocator_alloc_zeroed(ctx->allocator, size, sizeof(uint32_t), (void **)&pixels));

    res = editor_profiler_hud_render(&hud, pixels, TEST_PROFILER_FB_W, TEST_PROFILER_FB_H, 10.0f, 10.0f);
    TEST_CHECK_OK(ctx, res);

    bool has_pixels = false;
    for (size_t i = 0; i < TEST_PROFILER_FB_PIXELS; ++i) {
        if (pixels[i] != 0U) {
            has_pixels = true;
            break;
        }
    }
    TEST_CHECK_TRUE(ctx, has_pixels);

    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, pixels, size));
}

static void test_profiler_hud_invalid_arguments(TestCaseContext *ctx)
{
    EditorProfilerHud hud;
    TEST_CHECK_OK(ctx, editor_profiler_hud_init(&hud));

    TEST_CHECK_RESULT(ctx, editor_profiler_hud_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_profiler_hud_set_visible(NULL, true), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_FALSE(ctx, editor_profiler_hud_is_visible(NULL));

    TEST_CHECK_RESULT(ctx, editor_profiler_hud_update_frame(NULL, 0.016f, 0, 0, 0), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_profiler_hud_update_frame(&hud, 0.0f, 0, 0, 0), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, editor_profiler_hud_render(NULL, NULL, 0, 0, 0, 0), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_profiler_hud_render(&hud, NULL, 0, 0, 0, 0), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc PROFILER_TEST_CASES[] = {
    { TEST_CASE_PROFILER_INIT, test_profiler_hud_init_and_state },
    { TEST_CASE_PROFILER_UPDATE, test_profiler_hud_update_and_render },
    { TEST_CASE_PROFILER_INVALID, test_profiler_hud_invalid_arguments }
};

void test_editor_profiler_hud_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_PROFILER_HUD_SUITE_NAME;
    suite.cases = PROFILER_TEST_CASES;
    suite.case_count = sizeof(PROFILER_TEST_CASES) / sizeof(PROFILER_TEST_CASES[INDEX_FIRST]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
